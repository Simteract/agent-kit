// (c) Simteract 2025

#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "PlayerToolset.generated.h"

/**
 * One trace result. Distances are in meters. Locations are world positions in centimeters.
 */
USTRUCT(BlueprintType)
struct FAgentRayHit
{
	GENERATED_BODY()

	/** Yaw of the ray relative to the pawn forward axis. 0 is ahead, 90 is right. */
	UPROPERTY()
	float BearingDegrees = 0.f;

	UPROPERTY()
	float PitchDegrees = 0.f;

	UPROPERTY()
	bool bHit = false;

	/** Distance to the hit, or the full ray length when nothing was hit. */
	UPROPERTY()
	float DistanceMeters = 0.f;

	UPROPERTY()
	FString ActorName;

	UPROPERTY()
	FString ComponentName;

	UPROPERTY()
	FString PhysicalMaterial;

	UPROPERTY()
	FVector ImpactPoint = FVector::ZeroVector;

	UPROPERTY()
	FVector ImpactNormal = FVector::ZeroVector;
};

/** State of the player pawn and camera. Locations are world positions in centimeters. */
USTRUCT(BlueprintType)
struct FAgentPlayerInfo
{
	GENERATED_BODY()

	UPROPERTY()
	FString ControllerName;

	UPROPERTY()
	FString PawnName;

	UPROPERTY()
	FString PawnClass;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	/** Velocity in centimeters per second. */
	UPROPERTY()
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY()
	float SpeedKmh = 0.f;

	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;

	UPROPERTY()
	FVector CameraLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator CameraRotation = FRotator::ZeroRotator;

	UPROPERTY()
	float CameraFOV = 0.f;

	/** The actor that the pawn is attached to, for example a vehicle seat. Empty when not attached. */
	UPROPERTY()
	FString AttachedTo;

	/** A trace straight down from the pawn, up to 50 meters. */
	UPROPERTY()
	FAgentRayHit Ground;
};

/** An actor near the player pawn. Relative values use the pawn frame: X forward, Y right, Z up. */
USTRUCT(BlueprintType)
struct FAgentNearbyActor
{
	GENERATED_BODY()

	UPROPERTY()
	FString Name;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	FString Class;

	/** Distance from the pawn to the closest point of the actor bounds. The bounds come from the physics body of the root component, or else from the components. */
	UPROPERTY()
	float DistanceMeters = 0.f;

	/** Yaw from the pawn forward axis to the actor center. 0 is ahead, 90 is right, -90 is left. */
	UPROPERTY()
	float BearingDegrees = 0.f;

	/** Position of the actor center in the pawn frame, in meters. */
	UPROPERTY()
	FVector RelativeMeters = FVector::ZeroVector;

	/** Full size of the actor bounds, in meters. */
	UPROPERTY()
	FVector SizeMeters = FVector::ZeroVector;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	bool bIsPawn = false;

	/** Names of the interfaces that the actor class implements, for example "Usable". */
	UPROPERTY()
	TArray<FString> Interfaces;

	UPROPERTY()
	TArray<FName> Tags;
};

/** An Enhanced Input action that the player can trigger now. */
USTRUCT(BlueprintType)
struct FAgentInputAction
{
	GENERATED_BODY()

	/** The asset name. Use this name with InjectAction. */
	UPROPERTY()
	FString Name;

	UPROPERTY()
	FString Path;

	/** Boolean, Axis1D, Axis2D or Axis3D. */
	UPROPERTY()
	FString ValueType;

	/** Keys that the active mapping contexts map to this action. Use these names with PressKey and SetAxis. */
	UPROPERTY()
	TArray<FString> Keys;

	UPROPERTY()
	FString CurrentValue;
};

/**
 * Inspects and drives the player of a running PIE session.
 * Input tools work like a real player: keys go through the game viewport and the mapping contexts.
 * Input timers use game time, so they freeze while the session is paused. Use AdvancePIE to run them.
 * For other actors use the EditorToolset tools, for example get_actor_transform and get_properties.
 */
UCLASS()
class UPlayerToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/** Returns the player pawn, its movement, its camera and the ground below it. */
	UFUNCTION(meta = (AICallable))
	static FAgentPlayerInfo GetPlayerInfo();

	/**
	 * Lists actors near the player pawn, sorted by distance.
	 * @param RadiusMeters Maximum distance from the pawn to the actor bounds.
	 * @param MaxActors Maximum number of results.
	 * @param ClassFilter Only lists actors whose class or a parent class contains this text. "Actor" lists all actors.
	 * @param bIncludeLarge True also lists actors larger than 100 meters, for example landscape and sky.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FAgentNearbyActor> GetSurroundings(float RadiusMeters = 50.f, int32 MaxActors = 25, const FString& ClassFilter = TEXT("Actor"), bool bIncludeLarge = false);

	/**
	 * Casts a fan of rays around the player pawn on the visibility channel, like a radar.
	 * @param RayCount Number of rays spread evenly over 360 degrees. Ray 0 points forward.
	 * @param DistanceMeters Length of each ray.
	 * @param PitchDegrees Pitch of each ray. Negative values point down.
	 * @param HeightOffsetMeters Height of the ray origin above the pawn location.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FAgentRayHit> TraceAroundPawn(int32 RayCount = 8, float DistanceMeters = 50.f, float PitchDegrees = 0.f, float HeightOffsetMeters = 0.5f);

	/**
	 * Traces a line on the visibility channel in the PIE world.
	 * @param Start World position in centimeters.
	 * @param End World position in centimeters.
	 * @param bIgnorePlayer True ignores the pawn, its vehicle and attached actors.
	 */
	UFUNCTION(meta = (AICallable))
	static FAgentRayHit LineTrace(const FVector& Start, const FVector& End, bool bIgnorePlayer = true);

	/** Lists the Enhanced Input actions of the active mapping contexts, with their keys and current values. */
	UFUNCTION(meta = (AICallable))
	static TArray<FAgentInputAction> ListInputActions();

	/**
	 * Presses a key, for example "W", "E", "SpaceBar", "LeftMouseButton" or "Gamepad_FaceButton_Bottom".
	 * @param Key The FKey name.
	 * @param DurationSeconds Game time to hold the key. 0 releases after 1 tick. A negative value holds until ReleaseKey.
	 * @return The active simulated input.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FString> PressKey(const FString& Key, float DurationSeconds = 0.f);

	/** Releases a key that PressKey holds. @return The active simulated input. */
	UFUNCTION(meta = (AICallable))
	static TArray<FString> ReleaseKey(const FString& Key);

	/**
	 * Feeds an analog key every tick, for example "Gamepad_LeftX", "Gamepad_RightTriggerAxis" or "MouseX".
	 * Mouse axes are deltas per tick, so a constant value turns the camera continuously.
	 * @param Value The axis value. Gamepad sticks use -1 to 1, triggers use 0 to 1.
	 * @param DurationSeconds Game time to feed the value. A negative value feeds until StopAllInput or a new value.
	 * @return The active simulated input.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FString> SetAxis(const FString& Key, float Value, float DurationSeconds = -1.f);

	/**
	 * Injects a value into an Enhanced Input action directly, without keys. Triggers and modifiers of the action still apply.
	 * @param Action The action name from ListInputActions, or the full object path.
	 * @param Value The value. Boolean actions use X greater than 0. Axis1D uses X. Axis2D uses X and Y.
	 * @param DurationSeconds Game time to inject. 0 injects for 1 tick. A negative value injects until StopAllInput.
	 * @return The active simulated input.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FString> InjectAction(const FString& Action, FVector Value = FVector(1.0, 0.0, 0.0), float DurationSeconds = 0.f);

	/** Releases all simulated keys, sets all simulated axes to 0 and stops all action injection. */
	UFUNCTION(meta = (AICallable))
	static TArray<FString> StopAllInput();

	/**
	 * Makes the player controller possess a pawn directly. This skips game logic such as entering a vehicle.
	 * To test the real flow, walk to the vehicle and use its input action instead.
	 * @param PawnName The object name or editor label of the pawn.
	 */
	UFUNCTION(meta = (AICallable))
	static FAgentPlayerInfo PossessPawn(const FString& PawnName);

	/**
	 * Moves the player pawn and resets its physics state.
	 * @param Location World position in centimeters.
	 * @param Rotation The pawn rotation. The control rotation is set to the same value.
	 * @param bKeepVelocity False stops all linear and angular motion of the pawn.
	 */
	UFUNCTION(meta = (AICallable))
	static FAgentPlayerInfo TeleportPawn(const FVector& Location, const FRotator& Rotation, bool bKeepVelocity = false);

	/**
	 * Spawns an actor in the PIE world near the player pawn. The tool loads the class when it is not loaded.
	 * @param ClassPath A class path, for example "/Script/Engine.StaticMeshActor", or a blueprint asset path such as "/Game/Folder/BP_Name.BP_Name".
	 * @param OffsetMeters The spawn position in the pawn frame: X forward, Y right, Z up.
	 * @param YawDegrees The spawn yaw relative to the pawn.
	 * @return The object name of the new actor.
	 */
	UFUNCTION(meta = (AICallable))
	static FString SpawnActor(const FString& ClassPath, FVector OffsetMeters = FVector(3.0, 0.0, 0.5), float YawDegrees = 0.f);
};
