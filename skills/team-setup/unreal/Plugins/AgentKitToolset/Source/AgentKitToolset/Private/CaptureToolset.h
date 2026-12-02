// (c) Simteract 2025

#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "CaptureToolset.generated.h"

/** Where the capture camera is. */
UENUM()
enum class EAgentCaptureCamera : uint8
{
	/** The current view of the player camera. */
	PlayerCamera,
	/** A camera that orbits the target and looks at its center. Uses DistanceMeters, YawDegrees and PitchDegrees. */
	Orbit,
	/** A camera above the target that looks straight down. The top of the image is the target forward axis. */
	TopDown,
	/** A camera at Location with Rotation. */
	Fixed,
	/** A camera at Location that looks at the target center. */
	LookAt,
};

/** What the capture shows. */
UENUM()
enum class EAgentCaptureView : uint8
{
	/** The final image with lighting and post process. */
	FinalColor,
	Unlit,
	Wireframe,
	LightingOnly,
	DetailLighting,
	/** Collision geometry for the visibility channel. */
	CollisionVisibility,
	/** Collision geometry for the pawn channel. */
	CollisionPawn,
	BaseColor,
	/** World space normals mapped to RGB. */
	WorldNormal,
	/** Distance from the camera as grayscale. White is near. Black is at DepthRangeMeters or farther. */
	SceneDepth,
};

/** One view to capture. */
USTRUCT(BlueprintType)
struct FAgentCaptureView
{
	GENERATED_BODY()

	/** Part of the file name. */
	UPROPERTY()
	FString Name = TEXT("view");

	UPROPERTY()
	EAgentCaptureCamera Camera = EAgentCaptureCamera::PlayerCamera;

	UPROPERTY()
	EAgentCaptureView View = EAgentCaptureView::FinalColor;

	/** The actor for Orbit, TopDown and LookAt, by object name or label. Empty selects the player pawn. */
	UPROPERTY()
	FString TargetActor;

	/** Orbit distance, or TopDown height above the target. */
	UPROPERTY()
	float DistanceMeters = 8.f;

	/** Orbit direction from the target to the camera, relative to the target forward axis. 0 is in front, 180 is behind, 90 is right. */
	UPROPERTY()
	float YawDegrees = 180.f;

	/** Orbit elevation of the camera above the target. */
	UPROPERTY()
	float PitchDegrees = 20.f;

	/** Camera position for Fixed and LookAt, in world centimeters. */
	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	/** Camera rotation for Fixed. */
	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	/** Horizontal field of view. PlayerCamera uses the player value when this is 0. */
	UPROPERTY()
	float FOV = 0.f;

	/** TopDown only. A value above 0 makes an orthographic view of this width. */
	UPROPERTY()
	float OrthoWidthMeters = 0.f;

	/** SceneDepth only. The distance that maps to black. */
	UPROPERTY()
	float DepthRangeMeters = 100.f;

	/** True hides the player pawn and its attached actors. */
	UPROPERTY()
	bool bHidePlayer = false;

	/** Extra show flags, for example "Collision=1", "Bounds=1" or "Fog=0". */
	UPROPERTY()
	TArray<FString> ShowFlags;
};

/** A saved capture. Read the PNG file to see it. */
USTRUCT(BlueprintType)
struct FAgentCaptureResult
{
	GENERATED_BODY()

	/** Absolute path of the PNG file. */
	UPROPERTY()
	FString FilePath;

	UPROPERTY()
	int32 Width = 0;

	UPROPERTY()
	int32 Height = 0;

	UPROPERTY()
	FString View;

	UPROPERTY()
	FVector CameraLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator CameraRotation = FRotator::ZeroRotator;

	UPROPERTY()
	float FOV = 0.f;};

/**
 * Captures images of a running PIE session and saves them as PNG files.
 * The tools return file paths, not image data, so a caller can read the files as images.
 * For the level editor viewport outside PIE, use EditorToolset.EditorAppToolset.CaptureViewport.
 */
UCLASS()
class UCaptureToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/**
	 * Saves the PIE game viewport exactly as the player sees it.
	 * @param OutputDir Folder for the PNG file. A relative path starts at the project folder.
	 * @param Name Part of the file name.
	 * @param bIncludeUI True includes UMG widgets and other Slate content drawn over the viewport.
	 */
	UFUNCTION(meta = (AICallable))
	static FAgentCaptureResult CaptureGameView(const FString& OutputDir = TEXT("Saved/MCPCaptures"), const FString& Name = TEXT("game"), bool bIncludeUI = false);

	/**
	 * Renders views of the PIE world with a temporary scene capture and saves 1 PNG file for each view.
	 * The views do not change the player camera. Use several views in 1 call to compare angles or buffers.
	 * @param Views The views to render. An empty array renders 1 orbit view behind the player.
	 * @param OutputDir Folder for the PNG files. A relative path starts at the project folder.
	 * @param Width Image width in pixels.
	 * @param Height Image height in pixels.
	 */
	UFUNCTION(meta = (AICallable))
	static TArray<FAgentCaptureResult> CaptureViews(const TArray<FAgentCaptureView>& Views, const FString& OutputDir = TEXT("Saved/MCPCaptures"), int32 Width = 1280, int32 Height = 720);
};
