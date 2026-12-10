// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InspectorComponent.generated.h"

class UAtlantisInspectableComponent;
class UAtlantisInspectStage;
class UAtlantisViewControls;
struct FAtlantisViewControlSettings;
class UInputAction;
class UInputMappingContext;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisInspectChanged, UAtlantisInspectableComponent*, Inspectable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAtlantisInspectZoomChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAtlantisInspectRotated);

UCLASS(Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Atlantis Inspector"))
class PROJECTATLANTIS_API UAtlantisInspectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAtlantisInspectorComponent();

	/** Mapping context added while inspecting */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputMappingContext> InspectMappingContext;

	/** Gameplay contexts taken away while inspecting (movement, swimming, ballast...). Only the active ones are taken, and they come back on close */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TArray<TObjectPtr<UInputMappingContext>> RestrictedMappingContexts;

	/** Closes the inspect screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputAction> CloseAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputAction> RotateHoldAction;

	/** Only rotates while RotateHoldAction is held */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputAction> RotateAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputAction> ZoomAction;

	/** Degrees the object turns per unit of RotateAction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Controls", meta = (ClampMin = "0"))
	float RotationSpeed = 0.f;

	/** How much one unit of ZoomAction changes the zoom scale */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Controls", meta = (ClampMin = "0"))
	float ZoomSpeed = 0.f;

	/** Closest zoom, as a multiplier of the framed distance */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Controls",
		meta = (ClampMin = "0.01", ClampMax = "1"))
	float MinZoomScale = 1.f;

	/** Farthest zoom, as a multiplier of the framed distance */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Controls", meta = (ClampMin = "1"))
	float MaxZoomScale = 1.f;

	/** How much of the screen height the object fills (0-1). The distance to the camera is worked out from this and the object's size */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Framing",
		meta = (ClampMin = "0.01", ClampMax = "1"))
	float ScreenFillFraction = 0.f;

	/**
	 * Where the object's center sits on screen, as a fraction of half the screen: X right, Y up.
	 * (0,0) = screen center, (1,0) = right edge. Each object can add its own ScreenOffsetNudge
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Framing")
	FVector2D ScreenOffset = FVector2D::ZeroVector;

	/** Opens the inspect screen on this object, returns false on an invalid inspection */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Discoveries|Inspection")
	bool BeginInspect(UAtlantisInspectableComponent* Inspectable);

	/** Closes the inspect screen*/
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Discoveries|Inspection")
	void EndInspect();

	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool IsInspecting() const { return bInspecting; }

	/** The object being inspected, or null */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	UAtlantisInspectableComponent* GetInspectedObject() const { return InspectedObject.Get(); }

	/** The camera view the object was framed for. Fixed for the whole inspection, only valid while inspecting */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	FTransform GetInspectView() const;

	/** How far in front of the camera the object's center is right now (cm, along the view direction), zoom included */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	float GetInspectedObjectDistance() const;

	/** Where the inspected object's bounds center is right now (world), zoom included. Only valid while inspecting */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	FVector GetInspectedObjectCenter() const;

	/** The rotation the player has turned the object to. A pose override doesn't change it */
	FQuat GetPlayerObjectRotation() const;

	/** The zoom the player picked. A pose override doesn't change it */
	float GetPlayerZoomScale() const;

	/**
	 * Places the object at this rotation and zoom instead of the player's, and ignores rotate and zoom input until
	 * ClearPoseOverride. For moves the game makes on its own, like easing onto a part
	 */
	void SetPoseOverride(const FQuat& Rotation, float Zoom);

	/** Back to the player's own rotation and zoom, and to their control */
	void ClearPoseOverride();

	/** After the object is in view. Presentation (light, blur, widget) hooks here */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectChanged OnInspectStarted;

	/** Before the object goes back. Inspectable can be null if the object was destroyed mid-inspect */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectChanged OnInspectEnded;

	/** The object moved closer or farther (zoom). Read the new GetInspectedObjectDistance */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectZoomChanged OnInspectZoomChanged;

	/** The object turned (by the player or a pose override). Part focus hooks here */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectRotated OnInspectRotated;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Setup

	/// The player controller driving the owner, if any
	APlayerController* GetPlayerController() const;

	/// Packs this component's input and tuning properties for the view controls
	FAtlantisViewControlSettings MakeControlSettings() const;

	// Control Handlers

	/// The player pressed close
	void HandleCloseRequested() { EndInspect(); }

	/// The player turned the object
	///
	/// @param DegreesDelta Turn from the view controls
	void HandleRotated(FVector2D DegreesDelta);

	/// The player zoomed
	///
	/// @param NewZoomScale Zoom from the view controls
	void HandleZoomed(float NewZoomScale);

	// Runtime State

	/// Input, world freeze, rotate and zoom while inspecting
	UPROPERTY(Transient)
	TObjectPtr<UAtlantisViewControls> Controls;

	/// Holds the object in front of the camera while inspecting
	UPROPERTY(Transient)
	TObjectPtr<UAtlantisInspectStage> Stage;

	/// Object being inspected
	TWeakObjectPtr<UAtlantisInspectableComponent> InspectedObject;

	/// Separate from InspectedObject so we can still clean up if the object gets destroyed mid-inspect
	bool bInspecting = false;
};
