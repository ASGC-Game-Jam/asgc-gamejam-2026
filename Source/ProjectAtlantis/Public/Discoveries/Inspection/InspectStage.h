// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "InspectStage.generated.h"

class APlayerController;
class UAtlantisInspectableComponent;
class UPrimitiveComponent;

/// Holds an inspected object in front of the camera
///
/// Frames the object for the camera, moves it into view with collision and physics off, turns and
/// zooms it, and puts it back exactly where it was. Knows nothing about input or the screen
UCLASS()
class PROJECTATLANTIS_API UAtlantisInspectStage : public UObject
{
	GENERATED_BODY()

public:
	// Lifecycle

	/// Saves the object's state, frames it for the player's camera and moves it into view
	///
	/// @param Object Actor to inspect, with a Movable root
	/// @param Inspectable The object's inspect settings
	/// @param PlayerController Player whose camera frames the object
	/// @param ScreenFillFraction How much of the screen height the object fills (0-1)
	/// @param ScreenOffset Where the object's center sits on screen, as a fraction of half the screen
	void Place(
		AActor& Object,
		const UAtlantisInspectableComponent& Inspectable,
		const APlayerController& PlayerController,
		float ScreenFillFraction,
		const FVector2D& ScreenOffset
	);

	/// Puts the object back exactly as Place found it. Safe to call twice
	void Restore();

	// Posing

	/// Turns the object around the camera's axes, unless a pose override is active
	///
	/// @param DegreesDelta X turns around the camera's up axis, Y around its right axis
	/// @return True if the object turned
	bool Rotate(const FVector2D& DegreesDelta);

	/// Sets the zoom the player picked
	///
	/// @param InZoomScale Multiplier of the framed distance
	void SetZoomScale(float InZoomScale);

	/// Places the object at this rotation and zoom instead of the player's, until ClearPoseOverride
	///
	/// @param Rotation Object rotation to show
	/// @param Zoom Zoom scale to show
	void SetPoseOverride(
		const FQuat& Rotation,
		float Zoom
	);

	/// Back to the player's own rotation and zoom
	void ClearPoseOverride();

	// Queries

	/// A pose override is active
	bool HasPoseOverride() const { return bHasPoseOverride; }

	/// The camera view the object was framed for
	FTransform GetView() const { return FTransform(ViewRotation, ViewLocation); }

	/// How far in front of the camera the object's center is right now, zoom included
	float GetObjectDistance() const { return FramedDistance * GetAppliedZoomScale(); }

	/// Where the object's bounds center is right now (world), zoom included
	FVector GetObjectCenter() const;

	/// The rotation the player turned the object to, ignoring a pose override
	FQuat GetPlayerRotation() const { return ObjectRotation; }

	/// The zoom the player picked, ignoring a pose override
	float GetPlayerZoomScale() const { return ZoomScale; }

private:
	// Posing

	/// Places the object from the framing plus the applied rotation and zoom
	void ApplyObjectTransform();

	/// The pose override's rotation if there is one, the player's otherwise
	FQuat GetAppliedRotation() const { return bHasPoseOverride ? OverrideRotation : ObjectRotation; }

	/// The pose override's zoom if there is one, the player's otherwise
	float GetAppliedZoomScale() const { return bHasPoseOverride ? OverrideZoomScale : ZoomScale; }

	/// Re-runs the player's interaction trace, so the object loses its highlight once its collision is off
	void RefreshInteractorFocus() const;

	// Runtime State

	/// Object being held
	TWeakObjectPtr<AActor> MovedObject;

	/// Player the object is held for
	TWeakObjectPtr<AActor> Player;

	/// Object's transform before Place
	FTransform OriginalTransform;

	/// Object's collision before Place
	bool bOriginalCollisionEnabled = true;

	/// Components whose physics Place paused
	TArray<TWeakObjectPtr<UPrimitiveComponent>> PausedPhysicsComponents;

	/// Camera position the object was framed for
	FVector ViewLocation = FVector::ZeroVector;

	/// Camera rotation the object was framed for
	FQuat ViewRotation = FQuat::Identity;

	/// Tangent of half the camera's horizontal field of view
	float TanHalfHorizontalFOV = 0.f;

	/// Tangent of half the camera's vertical field of view
	float TanHalfVerticalFOV = 0.f;

	/// Screen offset the object was framed at
	FVector2D FramedScreenOffset = FVector2D::ZeroVector;

	/// Camera distance at zoom 1
	float FramedDistance = 0.f;

	/// The object's bounds center relative to its pivot, scaled but not rotated. Used to rotate around the center
	FVector ScaledLocalBoundsCenter = FVector::ZeroVector;

	/// Rotation the player turned the object to
	FQuat ObjectRotation = FQuat::Identity;

	/// Zoom the player picked
	float ZoomScale = 1.f;

	/// A pose override replaces the player's rotation and zoom
	bool bHasPoseOverride = false;

	/// Pose override rotation
	FQuat OverrideRotation = FQuat::Identity;

	/// Pose override zoom
	float OverrideZoomScale = 1.f;
};
