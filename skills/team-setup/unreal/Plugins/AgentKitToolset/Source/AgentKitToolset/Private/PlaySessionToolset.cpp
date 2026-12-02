// (c) Simteract 2025

#include "PlaySessionToolset.h"

#include "Containers/Ticker.h"
#include "HAL/PlatformMisc.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/ScopeLock.h"
#include "Editor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputDriver.h"
#include "Kismet2/DebuggerCommands.h"
#include "Misc/StringOutputDevice.h"
#include "AgentKitUtils.h"
#include "UObject/StrongObjectPtr.h"

/** The engine defines this global in UnrealEngine.cpp but declares it in no public header. */
extern ENGINE_API float GAverageFPS;

namespace
{
	/** The delay before the exit starts. The MCP server sends the reply in this time. */
	constexpr float QuitReplyFlushDelaySeconds = 1.0f;

	/**
	 * Collects the log lines that the engine writes while the object lives.
	 * Python print output and most console command output go only to the log.
	 * The device accepts lines from any thread, so the redirector does not queue them for a later flush.
	 */
	class FLogCapture : public FOutputDevice
	{
	public:
		FLogCapture()
		{
			GLog->AddOutputDevice(this);
		}

		virtual ~FLogCapture() override
		{
			Detach();
		}

		/** Stops the capture and returns the collected lines. */
		FString Finish()
		{
			Detach();
			FScopeLock Lock(&Mutex);
			return Text;
		}

		virtual bool CanBeUsedOnAnyThread() const override
		{
			return true;
		}

		virtual bool CanBeUsedOnMultipleThreads() const override
		{
			return true;
		}

	protected:
		virtual void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			FScopeLock Lock(&Mutex);
			Text += FString::Printf(TEXT("[%s] %s"), *Category.ToString(), Message);
			Text += LINE_TERMINATOR;
		}

	private:
		void Detach()
		{
			if (bAttached)
			{
				GLog->Flush();
				GLog->RemoveOutputDevice(this);
				bAttached = false;
			}
		}

		FCriticalSection Mutex;
		FString Text;
		bool bAttached = true;
	};

	FPlaySessionState MakeState()
	{
		FPlaySessionState State;
		State.FrameNumber = static_cast<int64>(GFrameCounter);
		State.AverageFPS = GAverageFPS;
		UWorld* World = AgentKit::GetPlayWorld();
		if (World == nullptr)
		{
			return State;
		}
		State.bIsRunning = true;
		State.bIsPaused = World->bDebugPauseExecution;
		State.bIsSimulating = GEditor->bIsSimulatingInEditor;
		State.MapName = World->GetMapName();
		State.GameTimeSeconds = World->GetTimeSeconds();
		State.RealTimeSeconds = World->GetRealTimeSeconds();
		if (const AWorldSettings* Settings = World->GetWorldSettings())
		{
			State.TimeDilation = Settings->TimeDilation;
		}
		return State;
	}

	/**
	 * Counts world ticks of the PIE world and pauses the session when the target is reached.
	 * The check runs on the core ticker, so it runs once between two world ticks and the frame count is exact.
	 */
	class FAdvanceWatcher : public TSharedFromThis<FAdvanceWatcher>
	{
	public:
		static void Start(UPlaySessionStateAsyncResult* InResult, UWorld* World, int32 Frames, float Seconds, float TimeoutSeconds, bool bFinishTimedInput)
		{
			TSharedRef<FAdvanceWatcher> Watcher = MakeShared<FAdvanceWatcher>();
			Watcher->Result = TStrongObjectPtr<UPlaySessionStateAsyncResult>(InResult);
			Watcher->World = World;
			Watcher->bFinishTimedInput = bFinishTimedInput;
			Watcher->TargetFrames = Seconds > 0.f ? 0 : FMath::Max(1, Frames);
			Watcher->TargetGameTime = World->GetTimeSeconds() + FMath::Max(0.f, Seconds);
			Watcher->Deadline = FPlatformTime::Seconds() + FMath::Max(1.f, TimeoutSeconds);
			Watcher->TickHandle = FWorldDelegates::OnWorldPostActorTick.AddLambda(
				[WeakWatcher = Watcher->AsWeak()](UWorld* TickedWorld, ELevelTick, float)
				{
					if (TSharedPtr<FAdvanceWatcher> Pinned = WeakWatcher.Pin(); Pinned && TickedWorld == Pinned->World.Get())
					{
						++Pinned->TickedFrames;
					}
				});
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
				[This = Watcher.ToSharedPtr()](float) mutable -> bool
				{
					const bool bContinue = This->OnTick();
					if (!bContinue)
					{
						FWorldDelegates::OnWorldPostActorTick.Remove(This->TickHandle);
						This.Reset();
					}
					return bContinue;
				}));
			FPlayWorldCommandCallbacks::ResumePlaySession_Clicked();
		}

	private:
		bool OnTick()
		{
			UWorld* PlayWorld = World.Get();
			if (PlayWorld == nullptr || PlayWorld != AgentKit::GetPlayWorld())
			{
				Result->SetError(TEXT("The play session ended before the advance completed."));
				return false;
			}
			const bool bReachedFrames = TargetFrames > 0 && TickedFrames >= TargetFrames;
			const bool bReachedTime = TargetFrames == 0 && PlayWorld->GetTimeSeconds() >= TargetGameTime;
			if ((bReachedFrames || bReachedTime) && ReachedGameTime < 0.0)
			{
				ReachedGameTime = PlayWorld->GetTimeSeconds();
			}
			const bool bInputSettled = !bFinishTimedInput || !FInputDriver::Get().HasPendingRelease(ReachedGameTime);
			if (ReachedGameTime >= 0.0 && bInputSettled)
			{
				FPlayWorldCommandCallbacks::PausePlaySession_Clicked();
				Result->SetValue(MakeState());
				return false;
			}
			if (FPlatformTime::Seconds() > Deadline)
			{
				FPlayWorldCommandCallbacks::PausePlaySession_Clicked();
				Result->SetError(FString::Printf(
					TEXT("Timed out after %d frames. The session is paused. If the editor is in the background, disable 'Use Less CPU when in Background'."),
					TickedFrames));
				return false;
			}
			return true;
		}

		TStrongObjectPtr<UPlaySessionStateAsyncResult> Result;
		TWeakObjectPtr<UWorld> World;
		FDelegateHandle TickHandle;
		int32 TargetFrames = 0;
		int32 TickedFrames = 0;
		double TargetGameTime = 0.0;
		double Deadline = 0.0;
		bool bFinishTimedInput = true;
		/** Game time when the frame or time target was first reached. Negative until then. */
		double ReachedGameTime = -1.0;
	};
}

FPlaySessionState UPlaySessionToolset::GetPlaySessionState()
{
	return MakeState();
}

FPlaySessionState UPlaySessionToolset::PausePIE()
{
	if (AgentKit::RequirePlayWorld() != nullptr)
	{
		FPlayWorldCommandCallbacks::PausePlaySession_Clicked();
	}
	return MakeState();
}

FPlaySessionState UPlaySessionToolset::ResumePIE()
{
	if (AgentKit::RequirePlayWorld() != nullptr)
	{
		FPlayWorldCommandCallbacks::ResumePlaySession_Clicked();
	}
	return MakeState();
}

UPlaySessionStateAsyncResult* UPlaySessionToolset::AdvancePIE(int32 Frames, float Seconds, float TimeoutSeconds, bool bFinishTimedInput)
{
	UPlaySessionStateAsyncResult* Result = NewObject<UPlaySessionStateAsyncResult>();
	UWorld* World = AgentKit::GetPlayWorld();
	if (World == nullptr)
	{
		Result->SetError(TEXT("No play session runs. Start one with EditorToolset.EditorAppToolset.StartPIE."));
		return Result;
	}
	FAdvanceWatcher::Start(Result, World, Frames, Seconds, TimeoutSeconds, bFinishTimedInput);
	return Result;
}

FString UPlaySessionToolset::ExecuteConsoleCommand(const FString& Command, bool bInPlayWorld)
{
	if (Command.IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("The command is empty."));
		return FString();
	}
	FLogCapture LogCapture;
	FString Output;
	UWorld* PlayWorld = AgentKit::GetPlayWorld();
	APlayerController* Controller = (bInPlayWorld && PlayWorld != nullptr) ? PlayWorld->GetFirstPlayerController() : nullptr;
	if (Controller != nullptr)
	{
		Output = Controller->ConsoleCommand(Command, true);
	}
	else
	{
		FStringOutputDevice ExecOutput;
		ExecOutput.SetAutoEmitLineTerminator(true);
		UWorld* World = (bInPlayWorld && PlayWorld != nullptr) ? PlayWorld : GEditor->GetEditorWorldContext().World();
		GEditor->Exec(World, *Command, ExecOutput);
		Output = ExecOutput;
	}
	const FString LogLines = LogCapture.Finish();
	if (LogLines.IsEmpty())
	{
		return Output;
	}
	return Output.IsEmpty() ? LogLines : Output + LINE_TERMINATOR + LogLines;
}

void UPlaySessionToolset::QuitEditor(bool bSkipSavePrompt)
{
	UE_LOG(LogAgentKit, Display, TEXT("QuitEditor was called through MCP. bSkipSavePrompt=%d"), bSkipSavePrompt);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([bSkipSavePrompt](float)
	{
		if (bSkipSavePrompt || GEngine == nullptr)
		{
			FPlatformMisc::RequestExit(false, TEXT("AgentKitToolset.QuitEditor"));
		}
		else
		{
			GEngine->DeferredCommands.Add(TEXT("QUIT_EDITOR"));
		}
		return false;
	}), QuitReplyFlushDelaySeconds);
}
