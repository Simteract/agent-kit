// (c) Simteract 2025

#include "CaptureToolset.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ShowFlags.h"
#include "AgentKitUtils.h"
#include "TextureResource.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"

namespace
{
	constexpr float CentimetersPerMeter = 100.f;
	constexpr int32 MaxCaptureSize = 4096;

	/**
	 * The first capture is a camera cut, so auto exposure jumps to its target.
	 * The eye adaptation result of one capture applies to the next capture, so the second capture has the correct exposure.
	 */
	constexpr int32 ExposureWarmupCaptures = 1;

	struct FCameraSetup
	{
		FVector Location = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		float FOV = 90.f;
		bool bOrthographic = false;
		float OrthoWidth = 0.f;
		const FPostProcessSettings* PostProcess = nullptr;
	};

	bool IsBufferView(EAgentCaptureView View)
	{
		return View == EAgentCaptureView::BaseColor || View == EAgentCaptureView::WorldNormal || View == EAgentCaptureView::SceneDepth;
	}

	ESceneCaptureSource GetCaptureSource(EAgentCaptureView View)
	{
		switch (View)
		{
		case EAgentCaptureView::BaseColor:
			return SCS_BaseColor;
		case EAgentCaptureView::WorldNormal:
			return SCS_Normal;
		case EAgentCaptureView::SceneDepth:
			return SCS_SceneDepth;
		default:
			return SCS_FinalColorLDR;
		}
	}

	TOptional<EViewModeIndex> GetViewMode(EAgentCaptureView View)
	{
		switch (View)
		{
		case EAgentCaptureView::Unlit:
			return VMI_Unlit;
		case EAgentCaptureView::Wireframe:
			return VMI_Wireframe;
		case EAgentCaptureView::LightingOnly:
			return VMI_LightingOnly;
		case EAgentCaptureView::DetailLighting:
			return VMI_Lit_DetailLighting;
		case EAgentCaptureView::CollisionVisibility:
			return VMI_CollisionVisibility;
		case EAgentCaptureView::CollisionPawn:
			return VMI_CollisionPawn;
		default:
			return {};
		}
	}

	FVector GetTargetCenter(const AActor* Target)
	{
		const FBox Box = AgentKit::GetActorBox(Target);
		return Box.IsValid && !Box.GetExtent().IsNearlyZero() ? Box.GetCenter() : Target->GetActorLocation();
	}

	bool MakeCameraSetup(const FAgentCaptureView& Spec, APlayerController* Controller, FCameraSetup& Out)
	{
		const FMinimalViewInfo& PlayerView = Controller->PlayerCameraManager->GetCameraCacheView();
		Out.FOV = Spec.FOV > 0.f ? Spec.FOV : PlayerView.FOV;
		Out.PostProcess = &PlayerView.PostProcessSettings;
		if (Spec.Camera == EAgentCaptureCamera::PlayerCamera)
		{
			Out.Location = PlayerView.Location;
			Out.Rotation = PlayerView.Rotation;
			return true;
		}
		if (Spec.Camera == EAgentCaptureCamera::Fixed)
		{
			Out.Location = Spec.Location;
			Out.Rotation = Spec.Rotation;
			return true;
		}
		const AActor* Target = Spec.TargetActor.IsEmpty()
			? Controller->GetPawn()
			: AgentKit::RequireActorByName(Controller->GetWorld(), Spec.TargetActor);
		if (Target == nullptr)
		{
			if (Spec.TargetActor.IsEmpty())
			{
				UKismetSystemLibrary::RaiseScriptError(TEXT("The view needs a target, and the player controller does not possess a pawn."));
			}
			return false;
		}
		const FVector Center = GetTargetCenter(Target);
		const float TargetYaw = Target->GetActorRotation().Yaw;
		const float Distance = Spec.DistanceMeters * CentimetersPerMeter;
		switch (Spec.Camera)
		{
		case EAgentCaptureCamera::Orbit:
			Out.Location = Center + FRotator(Spec.PitchDegrees, TargetYaw + Spec.YawDegrees, 0.f).Vector() * Distance;
			Out.Rotation = (Center - Out.Location).Rotation();
			break;
		case EAgentCaptureCamera::TopDown:
			Out.Location = Center + FVector(0.0, 0.0, Distance);
			Out.Rotation = FRotator(-90.f, TargetYaw, 0.f);
			Out.bOrthographic = Spec.OrthoWidthMeters > 0.f;
			Out.OrthoWidth = Spec.OrthoWidthMeters * CentimetersPerMeter;
			break;
		default:
			Out.Location = Spec.Location;
			Out.Rotation = (Center - Spec.Location).Rotation();
			break;
		}
		return true;
	}

	void ConfigureCapture(USceneCaptureComponent2D* Capture, const FAgentCaptureView& Spec, const FCameraSetup& Camera, UTextureRenderTarget2D* Target, APawn* Pawn)
	{
		Capture->bCaptureEveryFrame = false;
		Capture->bCaptureOnMovement = false;
		Capture->bAlwaysPersistRenderingState = true;
		Capture->TextureTarget = Target;
		Capture->CaptureSource = GetCaptureSource(Spec.View);
		Capture->FOVAngle = Camera.FOV;
		Capture->ProjectionType = Camera.bOrthographic ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective;
		Capture->OrthoWidth = Camera.OrthoWidth;
		if (Camera.PostProcess != nullptr)
		{
			Capture->PostProcessSettings = *Camera.PostProcess;
			Capture->PostProcessBlendWeight = 1.f;
		}
		if (const TOptional<EViewModeIndex> ViewMode = GetViewMode(Spec.View))
		{
			ApplyViewMode(*ViewMode, !Camera.bOrthographic, Capture->ShowFlags);
			EngineShowFlagOverride(ESFIM_Game, *ViewMode, Capture->ShowFlags, false);
		}
		if (Spec.ShowFlags.Num() > 0)
		{
			Capture->ShowFlags.SetFromString(*FString::Join(Spec.ShowFlags, TEXT(",")));
		}
		if (Spec.bHidePlayer && Pawn != nullptr)
		{
			for (AActor* Hidden : AgentKit::GetPlayerIgnoredActors(Pawn))
			{
				Capture->HiddenActors.Add(Hidden);
			}
		}
	}

	void ConvertBufferPixels(const TArray<FLinearColor>& Linear, EAgentCaptureView View, float DepthRangeMeters, TArray<FColor>& Out)
	{
		const float DepthRange = FMath::Max(1.f, DepthRangeMeters * CentimetersPerMeter);
		Out.SetNumUninitialized(Linear.Num());
		for (int32 Index = 0; Index < Linear.Num(); ++Index)
		{
			const FLinearColor& Pixel = Linear[Index];
			if (View == EAgentCaptureView::SceneDepth)
			{
				const float Near = 1.f - FMath::Clamp(Pixel.R / DepthRange, 0.f, 1.f);
				Out[Index] = FLinearColor(Near, Near, Near).ToFColor(false);
			}
			else if (View == EAgentCaptureView::WorldNormal)
			{
				Out[Index] = FLinearColor(Pixel.R * 0.5f + 0.5f, Pixel.G * 0.5f + 0.5f, Pixel.B * 0.5f + 0.5f).ToFColor(false);
			}
			else
			{
				Out[Index] = Pixel.ToFColorSRGB();
			}
		}
	}

	bool RenderView(const FAgentCaptureView& Spec, APlayerController* Controller, int32 Width, int32 Height, const FString& OutputDir, FAgentCaptureResult& Out)
	{
		FCameraSetup Camera;
		if (!MakeCameraSetup(Spec, Controller, Camera))
		{
			return false;
		}
		UWorld* World = Controller->GetWorld();
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ASceneCapture2D* CaptureActor = World->SpawnActor<ASceneCapture2D>(Camera.Location, Camera.Rotation, SpawnParams);
		if (CaptureActor == nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("Cannot spawn a scene capture actor in the PIE world."));
			return false;
		}
		const bool bBuffer = IsBufferView(Spec.View);
		UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
		Target->ClearColor = FLinearColor::Black;
		Target->InitCustomFormat(Width, Height, bBuffer ? PF_FloatRGBA : PF_B8G8R8A8, true);
		if (!bBuffer)
		{
			Target->TargetGamma = GEngine->GetDisplayGamma();
		}
		USceneCaptureComponent2D* Capture = CaptureActor->GetCaptureComponent2D();
		ConfigureCapture(Capture, Spec, Camera, Target, Controller->GetPawn());
		for (int32 Pass = 0; Pass <= ExposureWarmupCaptures; ++Pass)
		{
			Capture->bCameraCutThisFrame = Pass == 0;
			Capture->CaptureScene();
		}
		TArray<FColor> Pixels;
		FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
		bool bRead = false;
		if (bBuffer)
		{
			TArray<FLinearColor> Linear;
			bRead = Resource->ReadLinearColorPixels(Linear);
			ConvertBufferPixels(Linear, Spec.View, Spec.DepthRangeMeters, Pixels);
		}
		else
		{
			bRead = Resource->ReadPixels(Pixels);
		}
		CaptureActor->Destroy();
		Target->ReleaseResource();
		if (!bRead || Pixels.Num() != Width * Height)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("Cannot read the pixels of the scene capture."));
			return false;
		}
		Out.FilePath = AgentKit::MakeCapturePath(OutputDir, Spec.Name);
		if (!AgentKit::SavePng(Out.FilePath, Pixels, Width, Height))
		{
			UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("Cannot write '%s'."), *Out.FilePath));
			return false;
		}
		Out.Width = Width;
		Out.Height = Height;
		Out.View = StaticEnum<EAgentCaptureView>()->GetNameStringByValue(static_cast<int64>(Spec.View));
		Out.CameraLocation = Camera.Location;
		Out.CameraRotation = Camera.Rotation;
		Out.FOV = Camera.FOV;
		return true;
	}
}

FAgentCaptureResult UCaptureToolset::CaptureGameView(const FString& OutputDir, const FString& Name, bool bIncludeUI)
{
	FAgentCaptureResult Result;
	APlayerController* Controller = AgentKit::RequirePlayerController();
	UGameViewportClient* GameViewport = Controller != nullptr ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (GameViewport == nullptr || GameViewport->Viewport == nullptr)
	{
		if (Controller != nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("The PIE game viewport is not available."));
		}
		return Result;
	}
	TArray<FColor> Pixels;
	FIntPoint Size = GameViewport->Viewport->GetSizeXY();
	bool bRead = false;
	if (bIncludeUI)
	{
		const TSharedPtr<SViewport> Widget = GameViewport->GetGameViewportWidget();
		FIntVector WidgetSize = FIntVector::ZeroValue;
		bRead = Widget.IsValid() && FSlateApplication::Get().TakeScreenshot(Widget.ToSharedRef(), Pixels, WidgetSize);
		Size = FIntPoint(WidgetSize.X, WidgetSize.Y);
	}
	else
	{
		bRead = GameViewport->Viewport->ReadPixels(Pixels);
	}
	if (!bRead || Pixels.Num() != Size.X * Size.Y)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Cannot read the pixels of the game viewport."));
		return Result;
	}
	Result.FilePath = AgentKit::MakeCapturePath(OutputDir, Name);
	if (!AgentKit::SavePng(Result.FilePath, Pixels, Size.X, Size.Y))
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("Cannot write '%s'."), *Result.FilePath));
		return Result;
	}
	Result.Width = Size.X;
	Result.Height = Size.Y;
	Result.View = bIncludeUI ? TEXT("GameViewWithUI") : TEXT("GameView");
	Result.CameraLocation = Controller->PlayerCameraManager->GetCameraLocation();
	Result.CameraRotation = Controller->PlayerCameraManager->GetCameraRotation();
	Result.FOV = Controller->PlayerCameraManager->GetFOVAngle();
	return Result;
}

TArray<FAgentCaptureResult> UCaptureToolset::CaptureViews(const TArray<FAgentCaptureView>& Views, const FString& OutputDir, int32 Width, int32 Height)
{
	TArray<FAgentCaptureResult> Results;
	APlayerController* Controller = AgentKit::RequirePlayerController();
	if (Controller == nullptr || Controller->PlayerCameraManager == nullptr)
	{
		return Results;
	}
	const int32 ClampedWidth = FMath::Clamp(Width, 16, MaxCaptureSize);
	const int32 ClampedHeight = FMath::Clamp(Height, 16, MaxCaptureSize);
	TArray<FAgentCaptureView> Specs = Views;
	if (Specs.IsEmpty())
	{
		FAgentCaptureView& Default = Specs.AddDefaulted_GetRef();
		Default.Name = TEXT("orbit");
		Default.Camera = EAgentCaptureCamera::Orbit;
	}
	for (const FAgentCaptureView& Spec : Specs)
	{
		FAgentCaptureResult Result;
		if (!RenderView(Spec, Controller, ClampedWidth, ClampedHeight, OutputDir, Result))
		{
			break;
		}
		Results.Add(Result);
	}
	return Results;
}
