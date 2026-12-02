// (c) Simteract 2025

#include "InputDriver.h"

#include "Algo/AnyOf.h"
#include "Editor.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "AgentKitUtils.h"

namespace
{
	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem(FString& OutError)
	{
		UWorld* World = AgentKit::GetPlayWorld();
		ULocalPlayer* LocalPlayer = World != nullptr ? World->GetFirstLocalPlayerFromController() : nullptr;
		UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer != nullptr
			? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()
			: nullptr;
		if (Subsystem == nullptr)
		{
			OutError = TEXT("The play session has no local player with Enhanced Input.");
		}
		return Subsystem;
	}

	UGameViewportClient* GetGameViewport()
	{
		UWorld* World = AgentKit::GetPlayWorld();
		return World != nullptr ? World->GetGameViewport() : nullptr;
	}

	double MakeEndTime(double Now, float DurationSeconds)
	{
		return DurationSeconds < 0.f ? -1.0 : Now + DurationSeconds;
	}
}

FInputDriver& FInputDriver::Get()
{
	static FInputDriver Instance;
	return Instance;
}

void FInputDriver::Startup()
{
	PreActorTickHandle = FWorldDelegates::OnWorldPreActorTick.AddRaw(this, &FInputDriver::OnPreActorTick);
	EndPIEHandle = FEditorDelegates::EndPIE.AddRaw(this, &FInputDriver::OnEndPIE);
}

void FInputDriver::Shutdown()
{
	FWorldDelegates::OnWorldPreActorTick.Remove(PreActorTickHandle);
	FEditorDelegates::EndPIE.Remove(EndPIEHandle);
	HeldKeys.Reset();
	Axes.Reset();
	Actions.Reset();
	SettleTicksLeft = 0;
}

bool FInputDriver::PressKey(const FKey& Key, float DurationSeconds, FString& OutError)
{
	if (!SendKeyEvent(Key, true))
	{
		OutError = TEXT("The PIE game viewport is not available.");
		return false;
	}
	FHold& Hold = HeldKeys.FindOrAdd(Key);
	Hold.EndTime = MakeEndTime(GetGameTime(), DurationSeconds);
	Hold.TicksDone = 0;
	return true;
}

bool FInputDriver::ReleaseKey(const FKey& Key, FString& OutError)
{
	HeldKeys.Remove(Key);
	SettleTicksLeft = ReleaseSettleTicks;
	if (!SendKeyEvent(Key, false))
	{
		OutError = TEXT("The PIE game viewport is not available.");
		return false;
	}
	return true;
}

bool FInputDriver::SetAxis(const FKey& Key, float Value, float DurationSeconds, FString& OutError)
{
	if (GetGameViewport() == nullptr)
	{
		OutError = TEXT("The PIE game viewport is not available.");
		return false;
	}
	FHold& Hold = Axes.FindOrAdd(Key);
	Hold.EndTime = MakeEndTime(GetGameTime(), DurationSeconds);
	Hold.TicksDone = 0;
	Hold.Value = Value;
	return true;
}

bool FInputDriver::InjectAction(const UInputAction* Action, const FVector& Value, float DurationSeconds, FString& OutError)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetInputSubsystem(OutError);
	if (Subsystem == nullptr)
	{
		return false;
	}
	const FInputActionValue ActionValue(Action->ValueType, Value);
	if (DurationSeconds == 0.f)
	{
		Subsystem->InjectInputForAction(Action, ActionValue, {}, {});
		SettleTicksLeft = ReleaseSettleTicks;
		return true;
	}
	Subsystem->StartContinuousInputInjectionForAction(Action, ActionValue, {}, {});
	FHold& Hold = Actions.FindOrAdd(Action);
	Hold.EndTime = MakeEndTime(GetGameTime(), DurationSeconds);
	Hold.TicksDone = 0;
	return true;
}

void FInputDriver::StopAllInput()
{
	TArray<FKey> Keys;
	HeldKeys.GetKeys(Keys);
	for (const FKey& Key : Keys)
	{
		SendKeyEvent(Key, false);
	}
	for (const TPair<FKey, FHold>& Axis : Axes)
	{
		SendAxisEvent(Axis.Key, 0.f, 0.f);
	}
	for (const TPair<TWeakObjectPtr<const UInputAction>, FHold>& Action : Actions)
	{
		StopAction(Action.Key.Get());
	}
	HeldKeys.Reset();
	Axes.Reset();
	Actions.Reset();
	SettleTicksLeft = ReleaseSettleTicks;
}

bool FInputDriver::HasPendingRelease(double UntilGameTime) const
{
	auto EndsInTime = [UntilGameTime](const auto& Pair) { return Pair.Value.EndTime >= 0.0 && Pair.Value.EndTime <= UntilGameTime; };
	return SettleTicksLeft > 0
		|| Algo::AnyOf(HeldKeys, EndsInTime)
		|| Algo::AnyOf(Axes, EndsInTime)
		|| Algo::AnyOf(Actions, EndsInTime);
}

TArray<FString> FInputDriver::DescribeActiveInput() const
{
	auto DescribeEnd = [](const FHold& Hold)
	{
		return Hold.EndTime < 0.0 ? FString(TEXT("until stopped")) : FString::Printf(TEXT("until game time %.3f"), Hold.EndTime);
	};
	TArray<FString> Lines;
	for (const TPair<FKey, FHold>& Key : HeldKeys)
	{
		Lines.Add(FString::Printf(TEXT("key %s held %s"), *Key.Key.ToString(), *DescribeEnd(Key.Value)));
	}
	for (const TPair<FKey, FHold>& Axis : Axes)
	{
		Lines.Add(FString::Printf(TEXT("axis %s = %.3f %s"), *Axis.Key.ToString(), Axis.Value.Value, *DescribeEnd(Axis.Value)));
	}
	for (const TPair<TWeakObjectPtr<const UInputAction>, FHold>& Action : Actions)
	{
		Lines.Add(FString::Printf(TEXT("action %s injected %s"), *GetNameSafe(Action.Key.Get()), *DescribeEnd(Action.Value)));
	}
	return Lines;
}

bool FInputDriver::SendKeyEvent(const FKey& Key, bool bPressed)
{
	UGameViewportClient* GameViewport = GetGameViewport();
	if (GameViewport == nullptr)
	{
		return false;
	}
	const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	const FInputKeyEventArgs Args(GameViewport->Viewport, Device, Key, bPressed ? IE_Pressed : IE_Released, 1.f, false, FPlatformTime::Cycles64());
	GameViewport->InputKey(Args);
	return true;
}

bool FInputDriver::SendAxisEvent(const FKey& Key, float Value, float DeltaSeconds)
{
	UGameViewportClient* GameViewport = GetGameViewport();
	if (GameViewport == nullptr)
	{
		return false;
	}
	const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	const FInputKeyEventArgs Args(GameViewport->Viewport, Device, Key, Value, DeltaSeconds, 1, FPlatformTime::Cycles64());
	GameViewport->InputAxis(Args);
	return true;
}

void FInputDriver::StopAction(const UInputAction* Action)
{
	FString Error;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = GetInputSubsystem(Error);
	if (Subsystem != nullptr && Action != nullptr)
	{
		Subsystem->StopContinuousInputInjectionForAction(Action);
	}
}

void FInputDriver::OnPreActorTick(UWorld* World, ELevelTick TickType, float DeltaSeconds)
{
	if (World == nullptr || World != AgentKit::GetPlayWorld())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	SettleTicksLeft = FMath::Max(0, SettleTicksLeft - 1);
	for (auto It = HeldKeys.CreateIterator(); It; ++It)
	{
		if (IsExpired(It->Value, Now))
		{
			SendKeyEvent(It->Key, false);
			It.RemoveCurrent();
			SettleTicksLeft = ReleaseSettleTicks;
			continue;
		}
		++It->Value.TicksDone;
	}
	for (auto It = Axes.CreateIterator(); It; ++It)
	{
		if (IsExpired(It->Value, Now))
		{
			SendAxisEvent(It->Key, 0.f, DeltaSeconds);
			It.RemoveCurrent();
			SettleTicksLeft = ReleaseSettleTicks;
			continue;
		}
		SendAxisEvent(It->Key, It->Value.Value, DeltaSeconds);
		++It->Value.TicksDone;
	}
	for (auto It = Actions.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || IsExpired(It->Value, Now))
		{
			StopAction(It->Key.Get());
			It.RemoveCurrent();
			SettleTicksLeft = ReleaseSettleTicks;
			continue;
		}
		++It->Value.TicksDone;
	}
}

void FInputDriver::OnEndPIE(bool bIsSimulating)
{
	HeldKeys.Reset();
	Axes.Reset();
	Actions.Reset();
	SettleTicksLeft = 0;
}

bool FInputDriver::IsExpired(const FHold& Hold, double Now)
{
	return Hold.TicksDone >= 1 && Hold.EndTime >= 0.0 && Now >= Hold.EndTime;
}

double FInputDriver::GetGameTime() const
{
	const UWorld* World = AgentKit::GetPlayWorld();
	return World != nullptr ? World->GetTimeSeconds() : 0.0;
}
