// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectStage.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/AtlantisInteractorComponent.h"
#include "Discoveries/Inspection/InspectableComponent.h"

// Lifecycle

void UAtlantisInspectStage::Place(
	AActor& Object,
	const UAtlantisInspectableComponent& Inspectable,
	const APlayerController& PlayerController,
	float ScreenFillFraction,
	const FVector2D& ScreenOffset)
{
	MovedObject = &Object;
	Player = PlayerController.GetPawn();
	OriginalTransform = Object.GetActorTransform();
	bOriginalCollisionEnabled = Object.GetActorEnableCollision();

	// Physics and collision off: not needed while held, and collision would push the player around

	Object.SetActorEnableCollision(false);
	PausedPhysicsComponents.Reset();
	TArray<UPrimitiveComponent*> Primitives;
	Object.GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive->IsSimulatingPhysics())
		{
			Primitive->SetSimulatePhysics(false);
			PausedPhysicsComponents.Add(Primitive);
		}
	}
	RefreshInteractorFocus();

	// Size: the object's bounding sphere, centered on its bounds (not its pivot, which artists often put at the bottom)

	FVector BoundsCenter;
	FVector BoundsExtent;
	Object.GetActorBounds(false, BoundsCenter, BoundsExtent);
	const float ObjectRadius = BoundsExtent.Size();

	// Camera the object is framed for

	const APlayerCameraManager* Camera = PlayerController.PlayerCameraManager;
	ViewLocation = Camera->GetCameraLocation();
	ViewRotation = Camera->GetCameraRotation().Quaternion();
	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	PlayerController.GetViewportSize(ViewportWidth, ViewportHeight);
	const float AspectRatio = ViewportHeight > 0 ? static_cast<float>(ViewportWidth) / ViewportHeight : 1.f;
	TanHalfHorizontalFOV = FMath::Tan(FMath::DegreesToRadians(Camera->GetFOVAngle() * 0.5f));
	TanHalfVerticalFOV = TanHalfHorizontalFOV / AspectRatio;

	// Distance at which the sphere's diameter covers ScreenFillFraction of the screen height

	FramedDistance = ObjectRadius / (ScreenFillFraction * TanHalfVerticalFOV) * Inspectable.DistanceMultiplier;
	FramedScreenOffset = ScreenOffset + Inspectable.ScreenOffsetNudge;

	// Facing the camera = turned half a circle from the camera's direction, then the object's own start rotation

	const FQuat FacingCamera = ViewRotation * FRotator(0.f, 180.f, 0.f).Quaternion();
	ObjectRotation = FacingCamera * Inspectable.StartRotation.Quaternion();
	ZoomScale = 1.f;
	bHasPoseOverride = false;

	ScaledLocalBoundsCenter = OriginalTransform.InverseTransformPosition(BoundsCenter) * OriginalTransform.GetScale3D();
	ApplyObjectTransform();
}

void UAtlantisInspectStage::Restore()
{
	if (AActor* Object = MovedObject.Get())
	{
		Object->SetActorTransform(OriginalTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Object->SetActorEnableCollision(bOriginalCollisionEnabled);
		for (const TWeakObjectPtr<UPrimitiveComponent>& Primitive : PausedPhysicsComponents)
		{
			if (Primitive.IsValid())
			{
				Primitive->SetSimulatePhysics(true);
			}
		}
	}

	MovedObject.Reset();
	PausedPhysicsComponents.Reset();
	bHasPoseOverride = false;
}

// Posing

bool UAtlantisInspectStage::Rotate(const FVector2D& DegreesDelta)
{
	if (bHasPoseOverride)
	{
		return false;
	}

	// Turn around the camera's axes, not the object

	const FQuat Yaw(ViewRotation.GetUpVector(), FMath::DegreesToRadians(-DegreesDelta.X));
	const FQuat Pitch(ViewRotation.GetRightVector(), FMath::DegreesToRadians(DegreesDelta.Y));
	ObjectRotation = (Yaw * Pitch * ObjectRotation).GetNormalized();
	ApplyObjectTransform();
	return true;
}

void UAtlantisInspectStage::SetZoomScale(float InZoomScale)
{
	ZoomScale = InZoomScale;
	ApplyObjectTransform();
}

void UAtlantisInspectStage::SetPoseOverride(
	const FQuat& Rotation,
	float Zoom)
{
	bHasPoseOverride = true;
	OverrideRotation = Rotation;
	OverrideZoomScale = Zoom;
	ApplyObjectTransform();
}

void UAtlantisInspectStage::ClearPoseOverride()
{
	bHasPoseOverride = false;
	ApplyObjectTransform();
}

// Queries

FVector UAtlantisInspectStage::GetObjectCenter() const
{
	// The screen offset is recomputed at the zoomed distance, so zooming keeps the object at the same spot on screen

	const float Distance = FramedDistance * GetAppliedZoomScale();
	return ViewLocation
		+ ViewRotation.GetForwardVector() * Distance
		+ ViewRotation.GetRightVector() * (FramedScreenOffset.X * Distance * TanHalfHorizontalFOV)
		+ ViewRotation.GetUpVector() * (FramedScreenOffset.Y * Distance * TanHalfVerticalFOV);
}

// Posing (private)

void UAtlantisInspectStage::ApplyObjectTransform()
{
	AActor* Object = MovedObject.Get();
	if (!Object)
	{
		return;
	}

	const FQuat AppliedRotation = GetAppliedRotation();
	const FVector Location = GetObjectCenter() - AppliedRotation.RotateVector(ScaledLocalBoundsCenter);
	Object->SetActorLocationAndRotation(Location, AppliedRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void UAtlantisInspectStage::RefreshInteractorFocus() const
{
	const AActor* PlayerActor = Player.Get();
	if (UAtlantisInteractorComponent* Interactor = PlayerActor ? PlayerActor->FindComponentByClass<UAtlantisInteractorComponent>() : nullptr)
	{
		Interactor->RefreshFocus();
	}
}
