// (c) Simteract 2025

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "InputCoreTypes.h"

class UInputAction;
class UWorld;

/**
 * Feeds simulated input into the PIE game viewport.
 * The driver updates held keys, analog axes and injected actions before the actors of the PIE world tick.
 * The driver uses game time, so a paused session also freezes all input timers.
 * A hold always lasts for at least 1 world tick, so a press is never lost between two ticks.
 */
class FInputDriver
{
public:
	static FInputDriver& Get();

	void Startup();
	void Shutdown();

	/** Sends a key press now. DurationSeconds 0 releases after 1 tick. A negative value holds until ReleaseKey. */
	bool PressKey(const FKey& Key, float DurationSeconds, FString& OutError);
	bool ReleaseKey(const FKey& Key, FString& OutError);

	/** Feeds an analog key value every tick. A negative duration holds until StopAllInput or a new value. */
	bool SetAxis(const FKey& Key, float Value, float DurationSeconds, FString& OutError);

	/** Injects an Enhanced Input action value. DurationSeconds 0 injects 1 tick. A negative value holds until StopAllInput. */
	bool InjectAction(const UInputAction* Action, const FVector& Value, float DurationSeconds, FString& OutError);

	/** Releases all keys, sets all axes to 0 and stops all action injection. */
	void StopAllInput();

	TArray<FString> DescribeActiveInput() const;

	/**
	 * Returns true while a hold that ends at or before UntilGameTime runs, or while a recent release has not settled.
	 * AdvancePIE uses this value to finish short presses before it pauses.
	 */
	bool HasPendingRelease(double UntilGameTime) const;

private:
	/**
	 * World ticks to run after a release. Enhanced Input sees the release 1 tick late and sends Completed 1 tick after that.
	 * Paused frames drop action events, so a pause inside this window loses the Completed event.
	 */
	static constexpr int32 ReleaseSettleTicks = 4;

	struct FHold
	{
		/** Game time when the hold ends. A negative value holds until an explicit stop. */
		double EndTime = -1.0;
		int32 TicksDone = 0;
		float Value = 0.f;
	};

	bool SendKeyEvent(const FKey& Key, bool bPressed);
	bool SendAxisEvent(const FKey& Key, float Value, float DeltaSeconds);
	void StopAction(const UInputAction* Action);
	void OnPreActorTick(UWorld* World, ELevelTick TickType, float DeltaSeconds);
	void OnEndPIE(bool bIsSimulating);
	static bool IsExpired(const FHold& Hold, double Now);
	double GetGameTime() const;

	TMap<FKey, FHold> HeldKeys;
	TMap<FKey, FHold> Axes;
	TMap<TWeakObjectPtr<const UInputAction>, FHold> Actions;
	int32 SettleTicksLeft = 0;
	FDelegateHandle PreActorTickHandle;
	FDelegateHandle EndPIEHandle;
};
