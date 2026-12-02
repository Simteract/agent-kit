// (c) Simteract 2025

#include "AgentKitUtils.h"

#include "Editor.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Components/PrimitiveComponent.h"

DEFINE_LOG_CATEGORY(LogAgentKit);

namespace AgentKit
{
	UWorld* GetPlayWorld()
	{
		return GEditor != nullptr ? GEditor->PlayWorld.Get() : nullptr;
	}

	UWorld* RequirePlayWorld()
	{
		UWorld* World = GetPlayWorld();
		if (World == nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("No play session runs. Start one with EditorToolset.EditorAppToolset.StartPIE."));
		}
		return World;
	}

	APlayerController* RequirePlayerController()
	{
		UWorld* World = RequirePlayWorld();
		if (World == nullptr)
		{
			return nullptr;
		}
		APlayerController* Controller = World->GetFirstPlayerController();
		if (Controller == nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("The play session has no local player controller."));
		}
		return Controller;
	}

	APawn* RequirePlayerPawn()
	{
		APlayerController* Controller = RequirePlayerController();
		if (Controller == nullptr)
		{
			return nullptr;
		}
		APawn* Pawn = Controller->GetPawn();
		if (Pawn == nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("The player controller does not possess a pawn."));
		}
		return Pawn;
	}

	AActor* RequireActorByName(UWorld* World, const FString& Name)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->GetName() == Name || It->GetActorLabel() == Name)
			{
				return *It;
			}
		}
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("No actor has the name or label '%s'."), *Name));
		return nullptr;
	}

	TArray<AActor*> GetPlayerIgnoredActors(APawn* Pawn)
	{
		TArray<AActor*> Ignored = {Pawn};
		Pawn->GetAttachedActors(Ignored, false, true);
		if (AActor* Parent = Pawn->GetAttachParentActor())
		{
			Ignored.AddUnique(Parent);
			Parent->GetAttachedActors(Ignored, false, true);
		}
		return Ignored;
	}

	FString MakeCapturePath(const FString& OutputDir, const FString& BaseName)
	{
		const FString RequestedDir = OutputDir.IsEmpty() ? FString(DefaultCaptureDir) : OutputDir;
		const FString Dir = FPaths::IsRelative(RequestedDir) ? FPaths::Combine(FPaths::ProjectDir(), RequestedDir) : RequestedDir;
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString SafeName = FPaths::MakeValidFileName(BaseName.IsEmpty() ? TEXT("capture") : BaseName, TEXT('_'));
		const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S_%s"));
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(Dir, FString::Printf(TEXT("%s_%s.png"), *Stamp, *SafeName)));
	}

	bool SavePng(const FString& FilePath, TArray<FColor>& Pixels, int32 Width, int32 Height)
	{
		for (FColor& Pixel : Pixels)
		{
			Pixel.A = 255;
		}
		const FImageView Image(Pixels.GetData(), Width, Height, EGammaSpace::sRGB);
		return FImageUtils::SaveImageByExtension(*FilePath, Image);
	}

	FVector ToActorFrameMeters(const AActor* Frame, const FVector& WorldLocation)
	{
		const FVector Local = Frame->GetActorTransform().InverseTransformPositionNoScale(WorldLocation);
		return Local / 100.0;
	}

	float GetBearingDegrees(const AActor* Frame, const FVector& WorldLocation)
	{
		const FVector Local = Frame->GetActorTransform().InverseTransformPositionNoScale(WorldLocation);
		return FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
	}

	FBox GetActorBox(const AActor* Actor)
	{
		const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
		const FBodyInstance* Body = Root != nullptr ? Root->GetBodyInstance() : nullptr;
		if (Body != nullptr && Body->IsValidBodyInstance())
		{
			const FBox BodyBox = Body->GetBodyBounds();
			if (BodyBox.IsValid && !BodyBox.GetExtent().IsNearlyZero())
			{
				return BodyBox;
			}
		}
		FVector Origin;
		FVector Extent;
		Actor->GetActorBounds(true, Origin, Extent, true);
		if (Extent.IsNearlyZero())
		{
			Actor->GetActorBounds(false, Origin, Extent, true);
		}
		return FBox(Origin - Extent, Origin + Extent);
	}
}
