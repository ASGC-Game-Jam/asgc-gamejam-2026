// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectorComponent.h"
#include "Discoveries/Inspection/InspectableComponent.h"
#include "Discoveries/Inspection/InspectStage.h"
#include "Controls/ViewControls.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisInspector, Log, All);

UAtlantisInspectorComponent::UAtlantisInspectorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAtlantisInspectorComponent::BeginInspect(UAtlantisInspectableComponent* Inspectable)
{
	if (!Inspectable || IsInspecting())
	{
		return false;
	}

	APlayerController* PlayerController = GetPlayerController();
	if (!PlayerController)
	{
		UE_LOG(LogAtlantisInspector, Warning, TEXT("%s on %s: not player controlled, can't inspect."),
			*GetName(), *GetNameSafe(GetOwner()));
		return false;
	}

	if (!InspectMappingContext || !CloseAction)
	{
		UE_LOG(LogAtlantisInspector, Warning,
			TEXT("%s on %s: InspectMappingContext or CloseAction not set, refusing to inspect (the player could never close it)."),
			*GetName(), *GetNameSafe(GetOwner()));
		return false;
	}

	if (ScreenFillFraction <= 0.f)
	{
		UE_LOG(LogAtlantisInspector, Warning, TEXT("%s on %s: ScreenFillFraction not set, can't frame the object."),
			*GetName(), *GetNameSafe(GetOwner()));
		return false;
	}

	AActor* Object = Inspectable->GetOwner();
	const USceneComponent* ObjectRoot = Object ? Object->GetRootComponent() : nullptr;
	if (!ObjectRoot || ObjectRoot->Mobility != EComponentMobility::Movable)
	{
		UE_LOG(LogAtlantisInspector, Warning, TEXT("%s: root component must be Movable to be inspected."), *GetNameSafe(Object));
		return false;
	}

	// Move the object into view

	InspectedObject = Inspectable;
	bInspecting = true;

	Stage = NewObject<UAtlantisInspectStage>(this);
	Stage->Place(*Object, *Inspectable, *PlayerController, ScreenFillFraction, ScreenOffset);

	// Take over input and freeze the world, then route the player's turning and zooming to the object

	Controls = NewObject<UAtlantisViewControls>(this);
	Controls->OnCloseRequested.AddUObject(this, &UAtlantisInspectorComponent::HandleCloseRequested);
	Controls->OnRotated.AddUObject(this, &UAtlantisInspectorComponent::HandleRotated);
	Controls->OnZoomed.AddUObject(this, &UAtlantisInspectorComponent::HandleZoomed);
	Controls->Open(*PlayerController, MakeControlSettings());

	UE_LOG(LogAtlantisInspector, Log, TEXT("Inspecting %s (\"%s\")"),
		*GetNameSafe(Inspectable->GetOwner()), *Inspectable->DisplayName.ToString());
	OnInspectStarted.Broadcast(Inspectable);
	return true;
}

void UAtlantisInspectorComponent::EndInspect()
{
	if (!IsInspecting())
	{
		return;
	}

	// First, while everything is still in place, so listeners can clean up what they added

	OnInspectEnded.Broadcast(InspectedObject.Get());

	if (Controls)
	{
		Controls->Close();
		Controls = nullptr;
	}

	if (Stage)
	{
		Stage->Restore();
		Stage = nullptr;
	}

	UE_LOG(LogAtlantisInspector, Log, TEXT("Stopped inspecting %s"), *GetNameSafe(InspectedObject.IsValid() ? InspectedObject->GetOwner() : nullptr));
	InspectedObject.Reset();
	bInspecting = false;
}

void UAtlantisInspectorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndInspect();
	Super::EndPlay(EndPlayReason);
}

// Queries

FTransform UAtlantisInspectorComponent::GetInspectView() const
{
	return Stage ? Stage->GetView() : FTransform::Identity;
}

float UAtlantisInspectorComponent::GetInspectedObjectDistance() const
{
	return Stage ? Stage->GetObjectDistance() : 0.f;
}

FVector UAtlantisInspectorComponent::GetInspectedObjectCenter() const
{
	return Stage ? Stage->GetObjectCenter() : FVector::ZeroVector;
}

FQuat UAtlantisInspectorComponent::GetPlayerObjectRotation() const
{
	return Stage ? Stage->GetPlayerRotation() : FQuat::Identity;
}

float UAtlantisInspectorComponent::GetPlayerZoomScale() const
{
	return Stage ? Stage->GetPlayerZoomScale() : 1.f;
}

// Pose Override

void UAtlantisInspectorComponent::SetPoseOverride(const FQuat& Rotation, float Zoom)
{
	if (!IsInspecting() || !Stage)
	{
		return;
	}

	// The game drives the pose, so the player's turning and zooming are ignored until cleared

	Stage->SetPoseOverride(Rotation, Zoom);
	if (Controls)
	{
		Controls->SetRotateAndZoomEnabled(false);
	}

	OnInspectRotated.Broadcast();
	OnInspectZoomChanged.Broadcast();
}

void UAtlantisInspectorComponent::ClearPoseOverride()
{
	if (!Stage || !Stage->HasPoseOverride())
	{
		return;
	}

	Stage->ClearPoseOverride();
	if (Controls)
	{
		Controls->SetRotateAndZoomEnabled(true);
	}

	OnInspectRotated.Broadcast();
	OnInspectZoomChanged.Broadcast();
}

// Setup

APlayerController* UAtlantisInspectorComponent::GetPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
}

FAtlantisViewControlSettings UAtlantisInspectorComponent::MakeControlSettings() const
{
	FAtlantisViewControlSettings Settings;
	Settings.MappingContext = InspectMappingContext;
	Settings.RestrictedMappingContexts = RestrictedMappingContexts;
	Settings.CloseAction = CloseAction;
	Settings.RotateHoldAction = RotateHoldAction;
	Settings.RotateAction = RotateAction;
	Settings.ZoomAction = ZoomAction;
	Settings.RotationSpeed = RotationSpeed;
	Settings.ZoomSpeed = ZoomSpeed;
	Settings.MinZoomScale = MinZoomScale;
	Settings.MaxZoomScale = MaxZoomScale;
	return Settings;
}

// Control Handlers

void UAtlantisInspectorComponent::HandleRotated(FVector2D DegreesDelta)
{
	if (Stage && Stage->Rotate(DegreesDelta))
	{
		OnInspectRotated.Broadcast();
	}
}

void UAtlantisInspectorComponent::HandleZoomed(float NewZoomScale)
{
	if (Stage)
	{
		Stage->SetZoomScale(NewZoomScale);
		OnInspectZoomChanged.Broadcast();
	}
}
