// (c) Simteract 2025

#include "PlayerToolset.h"

#include "Components/PrimitiveComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedPlayerInput.h"
#include "EngineUtils.h"
#include "GameFramework/Info.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputDriver.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "AgentKitUtils.h"

namespace
{
	constexpr float CentimetersPerMeter = 100.f;
	constexpr float KmhPerCentimeterPerSecond = 0.036f;
	constexpr float GroundTraceMeters = 50.f;
	constexpr float LargeActorMeters = 100.f;

	FAgentRayHit Trace(UWorld* World, const FVector& Start, const FVector& End, const TArray<AActor*>& Ignored)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(AgentKitTrace), true);
		Params.bReturnPhysicalMaterial = true;
		Params.AddIgnoredActors(Ignored);
		FHitResult Hit;
		FAgentRayHit Result;
		Result.bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
		Result.DistanceMeters = (Result.bHit ? Hit.Distance : FVector::Dist(Start, End)) / CentimetersPerMeter;
		if (Result.bHit)
		{
			Result.ActorName = GetNameSafe(Hit.GetActor());
			Result.ComponentName = GetNameSafe(Hit.GetComponent());
			Result.PhysicalMaterial = GetNameSafe(Hit.PhysMaterial.Get());
			Result.ImpactPoint = Hit.ImpactPoint;
			Result.ImpactNormal = Hit.ImpactNormal;
		}
		return Result;
	}

	FAgentPlayerInfo MakePlayerInfo(APlayerController* Controller)
	{
		FAgentPlayerInfo Info;
		Info.ControllerName = Controller->GetName();
		Info.ControlRotation = Controller->GetControlRotation();
		if (const APlayerCameraManager* Camera = Controller->PlayerCameraManager)
		{
			Info.CameraLocation = Camera->GetCameraLocation();
			Info.CameraRotation = Camera->GetCameraRotation();
			Info.CameraFOV = Camera->GetFOVAngle();
		}
		APawn* Pawn = Controller->GetPawn();
		if (Pawn == nullptr)
		{
			return Info;
		}
		Info.PawnName = Pawn->GetName();
		Info.PawnClass = Pawn->GetClass()->GetName();
		Info.Location = Pawn->GetActorLocation();
		Info.Rotation = Pawn->GetActorRotation();
		Info.Velocity = Pawn->GetVelocity();
		Info.SpeedKmh = Info.Velocity.Size() * KmhPerCentimeterPerSecond;
		Info.AttachedTo = GetNameSafe(Pawn->GetAttachParentActor());
		const FVector Down = Info.Location - FVector(0.0, 0.0, GroundTraceMeters * CentimetersPerMeter);
		Info.Ground = Trace(Pawn->GetWorld(), Info.Location, Down, AgentKit::GetPlayerIgnoredActors(Pawn));
		Info.Ground.PitchDegrees = -90.f;
		return Info;
	}

	bool HasRelevantPrimitive(const AActor* Actor)
	{
		bool bRelevant = false;
		Actor->ForEachComponent<UPrimitiveComponent>(false, [&bRelevant](const UPrimitiveComponent* Primitive)
		{
			bRelevant |= Primitive->IsRegistered() && (Primitive->IsVisible() || Primitive->IsCollisionEnabled());
		});
		return bRelevant;
	}

	bool MatchesClassFilter(const AActor* Actor, const FString& ClassFilter)
	{
		if (ClassFilter.IsEmpty())
		{
			return true;
		}
		for (const UClass* Class = Actor->GetClass(); Class != nullptr; Class = Class->GetSuperClass())
		{
			if (Class->GetName().Contains(ClassFilter))
			{
				return true;
			}
		}
		return false;
	}

	UInputAction* FindAction(APlayerController* Controller, const FString& Name)
	{
		if (const UEnhancedPlayerInput* Input = Cast<UEnhancedPlayerInput>(Controller->PlayerInput))
		{
			for (const FEnhancedActionKeyMapping& Mapping : Input->GetEnhancedActionMappingsView())
			{
				if (Mapping.Action != nullptr && (Mapping.Action->GetName() == Name || Mapping.Action->GetPathName() == Name))
				{
					return const_cast<UInputAction*>(Mapping.Action.Get());
				}
			}
		}
		return Name.Contains(TEXT("/")) ? LoadObject<UInputAction>(nullptr, *Name) : nullptr;
	}

	FKey RequireKey(const FString& Name)
	{
		const FKey Key(*Name);
		if (!Key.IsValid())
		{
			UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("'%s' is not a valid FKey name."), *Name));
		}
		return Key;
	}

	TArray<FString> ReportInput(bool bSucceeded, const FString& Error)
	{
		if (!bSucceeded)
		{
			UKismetSystemLibrary::RaiseScriptError(Error);
		}
		return FInputDriver::Get().DescribeActiveInput();
	}
}

FAgentPlayerInfo UPlayerToolset::GetPlayerInfo()
{
	APlayerController* Controller = AgentKit::RequirePlayerController();
	return Controller != nullptr ? MakePlayerInfo(Controller) : FAgentPlayerInfo();
}

TArray<FAgentNearbyActor> UPlayerToolset::GetSurroundings(float RadiusMeters, int32 MaxActors, const FString& ClassFilter, bool bIncludeLarge)
{
	TArray<FAgentNearbyActor> Result;
	APawn* Pawn = AgentKit::RequirePlayerPawn();
	if (Pawn == nullptr)
	{
		return Result;
	}
	const TArray<AActor*> Ignored = AgentKit::GetPlayerIgnoredActors(Pawn);
	const FVector PawnLocation = Pawn->GetActorLocation();
	const double MaxDistanceSquared = FMath::Square(RadiusMeters * CentimetersPerMeter);
	for (TActorIterator<AActor> It(Pawn->GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Ignored.Contains(Actor) || Actor->IsA<AInfo>() || !MatchesClassFilter(Actor, ClassFilter) || !HasRelevantPrimitive(Actor))
		{
			continue;
		}
		const FBox Box = AgentKit::GetActorBox(Actor);
		const FVector Origin = Box.GetCenter();
		const FVector Extent = Box.GetExtent();
		const bool bTooLarge = Extent.GetMax() * 2.0 > LargeActorMeters * CentimetersPerMeter;
		if (Extent.IsNearlyZero() || (bTooLarge && !bIncludeLarge))
		{
			continue;
		}
		const double DistanceSquared = Box.ComputeSquaredDistanceToPoint(PawnLocation);
		if (DistanceSquared > MaxDistanceSquared)
		{
			continue;
		}
		FAgentNearbyActor& Entry = Result.AddDefaulted_GetRef();
		Entry.Name = Actor->GetName();
		Entry.Label = Actor->GetActorLabel();
		Entry.Class = Actor->GetClass()->GetName();
		Entry.DistanceMeters = FMath::Sqrt(DistanceSquared) / CentimetersPerMeter;
		Entry.BearingDegrees = AgentKit::GetBearingDegrees(Pawn, Origin);
		Entry.RelativeMeters = AgentKit::ToActorFrameMeters(Pawn, Origin);
		Entry.SizeMeters = Extent * 2.0 / CentimetersPerMeter;
		Entry.Location = Actor->GetActorLocation();
		Entry.bIsPawn = Actor->IsA<APawn>();
		Entry.Tags = Actor->Tags;
		for (const UClass* Class = Actor->GetClass(); Class != nullptr; Class = Class->GetSuperClass())
		{
			for (const FImplementedInterface& Interface : Class->Interfaces)
			{
				Entry.Interfaces.AddUnique(GetNameSafe(Interface.Class));
			}
		}
	}
	Result.Sort([](const FAgentNearbyActor& A, const FAgentNearbyActor& B) { return A.DistanceMeters < B.DistanceMeters; });
	if (Result.Num() > MaxActors)
	{
		Result.SetNum(FMath::Max(0, MaxActors));
	}
	return Result;
}

TArray<FAgentRayHit> UPlayerToolset::TraceAroundPawn(int32 RayCount, float DistanceMeters, float PitchDegrees, float HeightOffsetMeters)
{
	TArray<FAgentRayHit> Result;
	APawn* Pawn = AgentKit::RequirePlayerPawn();
	if (Pawn == nullptr)
	{
		return Result;
	}
	const TArray<AActor*> Ignored = AgentKit::GetPlayerIgnoredActors(Pawn);
	const FVector Origin = Pawn->GetActorLocation() + FVector(0.0, 0.0, HeightOffsetMeters * CentimetersPerMeter);
	const float PawnYaw = Pawn->GetActorRotation().Yaw;
	const int32 Count = FMath::Clamp(RayCount, 1, 360);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Bearing = FRotator::NormalizeAxis(360.f * Index / Count);
		const FVector Direction = FRotator(PitchDegrees, PawnYaw + Bearing, 0.f).Vector();
		FAgentRayHit& Hit = Result.Add_GetRef(Trace(Pawn->GetWorld(), Origin, Origin + Direction * DistanceMeters * CentimetersPerMeter, Ignored));
		Hit.BearingDegrees = Bearing;
		Hit.PitchDegrees = PitchDegrees;
	}
	return Result;
}

FAgentRayHit UPlayerToolset::LineTrace(const FVector& Start, const FVector& End, bool bIgnorePlayer)
{
	UWorld* World = AgentKit::RequirePlayWorld();
	if (World == nullptr)
	{
		return FAgentRayHit();
	}
	APlayerController* Controller = World->GetFirstPlayerController();
	APawn* Pawn = Controller != nullptr ? Controller->GetPawn() : nullptr;
	const TArray<AActor*> Ignored = (bIgnorePlayer && Pawn != nullptr) ? AgentKit::GetPlayerIgnoredActors(Pawn) : TArray<AActor*>();
	FAgentRayHit Hit = Trace(World, Start, End, Ignored);
	if (Pawn != nullptr)
	{
		Hit.BearingDegrees = AgentKit::GetBearingDegrees(Pawn, End);
	}
	Hit.PitchDegrees = (End - Start).Rotation().Pitch;
	return Hit;
}

TArray<FAgentInputAction> UPlayerToolset::ListInputActions()
{
	TArray<FAgentInputAction> Result;
	APlayerController* Controller = AgentKit::RequirePlayerController();
	const UEnhancedPlayerInput* Input = Controller != nullptr ? Cast<UEnhancedPlayerInput>(Controller->PlayerInput) : nullptr;
	if (Input == nullptr)
	{
		if (Controller != nullptr)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("The player controller does not use Enhanced Input."));
		}
		return Result;
	}
	TMap<const UInputAction*, int32> IndexByAction;
	for (const FEnhancedActionKeyMapping& Mapping : Input->GetEnhancedActionMappingsView())
	{
		const UInputAction* Action = Mapping.Action.Get();
		if (Action == nullptr)
		{
			continue;
		}
		int32& Index = IndexByAction.FindOrAdd(Action, INDEX_NONE);
		if (Index == INDEX_NONE)
		{
			Index = Result.Num();
			FAgentInputAction& Entry = Result.AddDefaulted_GetRef();
			Entry.Name = Action->GetName();
			Entry.Path = Action->GetPathName();
			Entry.ValueType = StaticEnum<EInputActionValueType>()->GetNameStringByValue(static_cast<int64>(Action->ValueType));
			Entry.CurrentValue = Input->GetActionValue(Action).ToString();
		}
		Result[Index].Keys.AddUnique(Mapping.Key.ToString());
	}
	return Result;
}

TArray<FString> UPlayerToolset::PressKey(const FString& Key, float DurationSeconds)
{
	const FKey ParsedKey = RequireKey(Key);
	if (!ParsedKey.IsValid())
	{
		return {};
	}
	FString Error;
	return ReportInput(FInputDriver::Get().PressKey(ParsedKey, DurationSeconds, Error), Error);
}

TArray<FString> UPlayerToolset::ReleaseKey(const FString& Key)
{
	const FKey ParsedKey = RequireKey(Key);
	if (!ParsedKey.IsValid())
	{
		return {};
	}
	FString Error;
	return ReportInput(FInputDriver::Get().ReleaseKey(ParsedKey, Error), Error);
}

TArray<FString> UPlayerToolset::SetAxis(const FString& Key, float Value, float DurationSeconds)
{
	const FKey ParsedKey = RequireKey(Key);
	if (!ParsedKey.IsValid())
	{
		return {};
	}
	if (!ParsedKey.IsAxis1D())
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("'%s' is not an analog key. Use PressKey for buttons."), *Key));
		return {};
	}
	FString Error;
	return ReportInput(FInputDriver::Get().SetAxis(ParsedKey, Value, DurationSeconds, Error), Error);
}

TArray<FString> UPlayerToolset::InjectAction(const FString& Action, FVector Value, float DurationSeconds)
{
	APlayerController* Controller = AgentKit::RequirePlayerController();
	if (Controller == nullptr)
	{
		return {};
	}
	const UInputAction* InputAction = FindAction(Controller, Action);
	if (InputAction == nullptr)
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("No input action '%s'. Use ListInputActions to see the active actions."), *Action));
		return {};
	}
	FString Error;
	return ReportInput(FInputDriver::Get().InjectAction(InputAction, Value, DurationSeconds, Error), Error);
}

TArray<FString> UPlayerToolset::StopAllInput()
{
	FInputDriver::Get().StopAllInput();
	return FInputDriver::Get().DescribeActiveInput();
}

FAgentPlayerInfo UPlayerToolset::PossessPawn(const FString& PawnName)
{
	APlayerController* Controller = AgentKit::RequirePlayerController();
	if (Controller == nullptr)
	{
		return FAgentPlayerInfo();
	}
	APawn* Pawn = Cast<APawn>(AgentKit::RequireActorByName(Controller->GetWorld(), PawnName));
	if (Pawn == nullptr)
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("'%s' is not a pawn."), *PawnName));
		return FAgentPlayerInfo();
	}
	Controller->Possess(Pawn);
	return MakePlayerInfo(Controller);
}

FAgentPlayerInfo UPlayerToolset::TeleportPawn(const FVector& Location, const FRotator& Rotation, bool bKeepVelocity)
{
	APawn* Pawn = AgentKit::RequirePlayerPawn();
	if (Pawn == nullptr)
	{
		return FAgentPlayerInfo();
	}
	Pawn->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::ResetPhysics);
	if (!bKeepVelocity)
	{
		if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Pawn->GetRootComponent()); Root && Root->IsSimulatingPhysics())
		{
			Root->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Root->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
		if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
		{
			Movement->StopMovementImmediately();
		}
	}
	APlayerController* Controller = Cast<APlayerController>(Pawn->GetController());
	if (Controller != nullptr)
	{
		Controller->SetControlRotation(Rotation);
	}
	return Controller != nullptr ? MakePlayerInfo(Controller) : FAgentPlayerInfo();
}

FString UPlayerToolset::SpawnActor(const FString& ClassPath, FVector OffsetMeters, float YawDegrees)
{
	APawn* Pawn = AgentKit::RequirePlayerPawn();
	if (Pawn == nullptr)
	{
		return FString();
	}
	UClass* Class = LoadClass<AActor>(nullptr, *ClassPath);
	if (Class == nullptr && !ClassPath.EndsWith(TEXT("_C")))
	{
		Class = LoadClass<AActor>(nullptr, *(ClassPath + TEXT("_C")));
	}
	if (Class == nullptr)
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("Cannot load the actor class '%s'."), *ClassPath));
		return FString();
	}
	const FVector Location = Pawn->GetActorTransform().TransformPositionNoScale(OffsetMeters * 100.0);
	const FRotator Rotation(0.f, Pawn->GetActorRotation().Yaw + YawDegrees, 0.f);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AActor* Actor = Pawn->GetWorld()->SpawnActor<AActor>(Class, Location, Rotation, SpawnParams);
	if (Actor == nullptr)
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(TEXT("Cannot spawn '%s'."), *Class->GetPathName()));
		return FString();
	}
	return Actor->GetName();
}
