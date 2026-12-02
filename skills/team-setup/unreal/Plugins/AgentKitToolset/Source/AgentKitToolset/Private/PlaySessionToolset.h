// (c) Simteract 2025

#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolCallAsyncResult.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "PlaySessionToolset.generated.h"

/** The state of the play session and its clock. */
USTRUCT(BlueprintType)
struct FPlaySessionState
{
	GENERATED_BODY()

	/** True when a PIE or Simulate session exists. */
	UPROPERTY()
	bool bIsRunning = false;

	/** True when the session is paused. A paused world does not tick, so physics, timers and input stop. */
	UPROPERTY()
	bool bIsPaused = false;

	/** True for Simulate In Editor, false for Play In Editor. */
	UPROPERTY()
	bool bIsSimulating = false;

	UPROPERTY()
	FString MapName;

	/** World time in seconds. It includes time dilation and stops while the session is paused. */
	UPROPERTY()
	double GameTimeSeconds = 0.0;

	/** Real time since the session started, in seconds. */
	UPROPERTY()
	double RealTimeSeconds = 0.0;

	/** The engine frame counter. */
	UPROPERTY()
	int64 FrameNumber = 0;

	UPROPERTY()
	float TimeDilation = 1.f;

	/** Average frames per second of the editor process. */
	UPROPERTY()
	float AverageFPS = 0.f;
};

/** Async result that completes with the play session state. */
UCLASS()
class UPlaySessionStateAsyncResult : public UToolCallAsyncResult
{
	GENERATED_BODY()

public:
	bool SetValue(const FPlaySessionState& InValue)
	{
		return MaybeBroadcastSuccessfulCompletion(FPlaySessionState(InValue), Value);
	}

	UPROPERTY()
	FPlaySessionState Value;
};

/**
 * Controls the clock of a running PIE session and runs console commands.
 * Use EditorToolset.EditorAppToolset.StartPIE and StopPIE to start and stop the session.
 * A good loop for an agent is: PausePIE, set inputs, AdvancePIE, then inspect or capture.
 */
UCLASS()
class UPlaySessionToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/** Returns the state of the play session. The result has bIsRunning false when no session exists. */
	UFUNCTION(meta = (AICallable))
	static FPlaySessionState GetPlaySessionState();

	/** Pauses the play session. The world stops ticking until ResumePIE or AdvancePIE. */
	UFUNCTION(meta = (AICallable))
	static FPlaySessionState PausePIE();

	/** Resumes a paused play session. */
	UFUNCTION(meta = (AICallable))
	static FPlaySessionState ResumePIE();

	/**
	 * Runs the play session for a number of frames or game seconds, then pauses it.
	 * Held keys, axes and injected actions stay active while the session runs.
	 * @param Frames Number of world ticks to run. Used when Seconds is 0. 0 for both means 1 frame.
	 * @param Seconds Game time to run, in seconds. Game time includes time dilation.
	 * @param TimeoutSeconds Real time limit. The tool pauses the session and fails after this limit.
	 * @param bFinishTimedInput True runs past the target until presses that end inside the advance have released and their release events ran.
	 *        A paused session drops action events, so without this a short press can lose its Completed event.
	 * @return The state after the session paused again.
	 */
	UFUNCTION(meta = (AICallable))
	static UPlaySessionStateAsyncResult* AdvancePIE(int32 Frames = 0, float Seconds = 0.f, float TimeoutSeconds = 120.f, bool bFinishTimedInput = true);

	/**
	 * Runs a console command, for example "slomo 0.5", "show Collision" or "stat unit".
	 * @param Command The console command line.
	 * @param bInPlayWorld True runs the command through the PIE player controller, like the in-game console.
	 *        False runs it in the editor world. The PIE player is used only when a session runs.
	 * @return The text output of the command, then the log lines that the command wrote.
	 *         "py <file>" runs an editor Python file, and its print output comes back in the log lines.
	 */
	UFUNCTION(meta = (AICallable))
	static FString ExecuteConsoleCommand(const FString& Command, bool bInPlayWorld = true);

	/**
	 * Closes the editor about 1 second after the call returns, so the reply reaches the client first.
	 * The QUIT_EDITOR console command inside an MCP call freezes the editor, because the exit starts before the reply is sent.
	 * Without bSkipSavePrompt the editor exits like File > Exit and can show a save dialog. Nobody can answer that dialog through MCP.
	 * @param bSkipSavePrompt True exits at once and discards unsaved changes.
	 */
	UFUNCTION(meta = (AICallable))
	static void QuitEditor(bool bSkipSavePrompt = false);
};
