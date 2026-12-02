// (c) Simteract 2025

#pragma once

#include "CoreMinimal.h"

class AActor;
class APawn;
class APlayerController;
class UWorld;

DECLARE_LOG_CATEGORY_EXTERN(LogAgentKit, Log, All);

namespace AgentKit
{
	/** Returns the PIE world, or nullptr when no play session runs. */
	UWorld* GetPlayWorld();

	/** Returns the PIE world. Raises a script error and returns nullptr when no play session runs. */
	UWorld* RequirePlayWorld();

	/** Returns the first local player controller of the PIE world. Raises a script error when there is none. */
	APlayerController* RequirePlayerController();

	/** Returns the pawn of the first local player. Raises a script error when there is none. */
	APawn* RequirePlayerPawn();

	/** Finds an actor by object name or by editor label. Raises a script error when nothing matches. */
	AActor* RequireActorByName(UWorld* World, const FString& Name);

	/** Returns the actors that ignore traces from the player: the pawn, its attach parent, and attached children. */
	TArray<AActor*> GetPlayerIgnoredActors(APawn* Pawn);

	/**
	 * The default folder for captures, relative to the project folder.
	 * Tool parameters use this as the default because the toolset registry treats an empty string default as no default.
	 */
	inline constexpr const TCHAR* DefaultCaptureDir = TEXT("Saved/MCPCaptures");

	/**
	 * Makes an absolute PNG path. A relative OutputDir starts at the project folder. An empty OutputDir selects DefaultCaptureDir.
	 * The file name has a timestamp prefix, so repeated captures never overwrite each other.
	 */
	FString MakeCapturePath(const FString& OutputDir, const FString& BaseName);

	/** Writes BGRA pixels to a PNG file. The alpha channel is forced to opaque. */
	bool SavePng(const FString& FilePath, TArray<FColor>& Pixels, int32 Width, int32 Height);

	/** Converts a world location into the frame of an actor: X forward, Y right, Z up, in meters. */
	FVector ToActorFrameMeters(const AActor* Frame, const FVector& WorldLocation);

	/** Returns the yaw from the forward axis of an actor to a world location. 0 is ahead, 90 is right, -90 is left. */
	float GetBearingDegrees(const AActor* Frame, const FVector& WorldLocation);

	/**
	 * Returns the world bounds of an actor for distances, sizes and camera targets.
	 * The physics body of a primitive root comes first: the chassis of a vehicle, or the capsule of a character.
	 * Skeletal mesh bounds include every physics body, so one broken part that falls away can make them hundreds of meters wide.
	 * Without a root body, the function uses the colliding components, and then all components.
	 */
	FBox GetActorBox(const AActor* Actor);
}
