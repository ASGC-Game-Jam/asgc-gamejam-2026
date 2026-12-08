// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ViewControls.generated.h"

class APlayerController;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/// Controls a full-screen view uses while it is open: its input, how fast it turns and how far it zooms
USTRUCT(BlueprintType)
struct PROJECTATLANTIS_API FAtlantisViewControlSettings
{
	GENERATED_BODY()

	// Input

	/// Mapping context added while the view is open
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TObjectPtr<UInputMappingContext> MappingContext;

	/// Gameplay contexts taken away while the view is open, e.g. movement and swimming. Only the ones
	/// active when the view opens are taken, and they come back on close
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TArray<TObjectPtr<UInputMappingContext>> RestrictedMappingContexts;

	/// Closes the view
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TObjectPtr<UInputAction> CloseAction;

	/// When set, Rotate Action only turns the view while this is held. When empty, it always does
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TObjectPtr<UInputAction> RotateHoldAction;

	/// Turns the view, a 2D axis
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TObjectPtr<UInputAction> RotateAction;

	/// Zooms the view, a 1D axis
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls")
	TObjectPtr<UInputAction> ZoomAction;

	// Tuning

	/// Degrees turned per unit of Rotate Action
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls", meta = (ClampMin = "0"))
	float RotationSpeed = 0.f;

	/// How much one unit of Zoom Action changes the zoom scale
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls", meta = (ClampMin = "0"))
	float ZoomSpeed = 0.f;

	/// Smallest zoom scale
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls", meta = (ClampMin = "0.01", ClampMax = "1"))
	float MinZoomScale = 1.f;

	/// Largest zoom scale
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|View Controls", meta = (ClampMin = "1"))
	float MaxZoomScale = 1.f;
};

/// Turned by the player, in degrees: X follows horizontal input, Y vertical input
DECLARE_MULTICAST_DELEGATE_OneParam(FOnAtlantisViewRotated, FVector2D);

/// Zoom scale changed, carries the new scale
DECLARE_MULTICAST_DELEGATE_OneParam(FOnAtlantisViewZoomed, float);

/// The player pressed close
DECLARE_MULTICAST_DELEGATE(FOnAtlantisViewCloseRequested);

/// Runs the controls of a full-screen view (inspect screen, map...)
///
/// While open it freezes the world, takes over the player's input with its own mapping context, and
/// turns rotate and zoom input into events. It knows nothing about what the view shows: the screen
/// that owns it decides what turning and zooming mean and adds its own limits
UCLASS()
class PROJECTATLANTIS_API UAtlantisViewControls : public UObject
{
	GENERATED_BODY()

public:
	// Lifecycle

	/// Freezes the world and takes over the player's input
	///
	/// @param PlayerController Player whose input is taken over
	/// @param Settings Input and tuning to use until Close
	/// @return False if already open or the settings have no Mapping Context or Close Action
	bool Open(
		APlayerController& PlayerController,
		const FAtlantisViewControlSettings& Settings
	);

	/// Gives the player their input back and unfreezes the world. Safe to call when closed
	void Close();

	// Queries

	/// True between Open and Close
	bool IsOpen() const { return bOpen; }

	/// Current zoom scale, 1 on open
	float GetZoomScale() const { return ZoomScale; }

	/// Input component of the open view, to bind actions of its own (null when closed)
	UEnhancedInputComponent* GetInputComponent() const { return InputComponent; }

	// Control

	/// Stops or resumes rotate and zoom input, e.g. while the game moves the view on its own
	///
	/// @param bEnabled False to ignore rotate and zoom input
	void SetRotateAndZoomEnabled(bool bEnabled) { bRotateAndZoomEnabled = bEnabled; }

	// Events

	/// The player turned the view
	FOnAtlantisViewRotated OnRotated;

	/// The player zoomed the view
	FOnAtlantisViewZoomed OnZoomed;

	/// The player pressed close. The owner decides how to close
	FOnAtlantisViewCloseRequested OnCloseRequested;

private:
	// Setup

	/// Pushes a blocking input component with the view's bindings, adds its mapping context and
	/// restricts the gameplay contexts
	///
	/// @param PlayerController Player whose input is taken over
	void PushInput(APlayerController& PlayerController);

	/// Undoes PushInput
	void PopInput();

	/// Adds the view's mapping context through the Atlantis controller, or straight to the input
	/// subsystem for any other controller, and restricts the active gameplay contexts
	///
	/// @param PlayerController Player whose contexts change
	void AddMappingContexts(APlayerController& PlayerController);

	/// Undoes AddMappingContexts
	///
	/// @param PlayerController Player whose contexts change
	void RemoveMappingContexts(APlayerController& PlayerController);

	/// Slows the world to the engine's minimum time dilation, so it looks paused
	void FreezeWorld();

	/// Restores the time dilation FreezeWorld saved
	void UnfreezeWorld();

	// Input Handlers

	/// Close Action pressed
	void HandleClose() { OnCloseRequested.Broadcast(); }

	/// Rotate Hold Action pressed
	void HandleRotateHoldStarted() { bRotateHeld = true; }

	/// Rotate Hold Action released
	void HandleRotateHoldCompleted() { bRotateHeld = false; }

	/// Rotate Action moved
	///
	/// @param Value 2D axis value
	void HandleRotate(const FInputActionValue& Value);

	/// Zoom Action moved
	///
	/// @param Value 1D axis value
	void HandleZoom(const FInputActionValue& Value);

	/// Priority of the view's mapping context. Above the gameplay contexts (0) that also use the mouse
	/// (look, UI click) so the view gets it first, below the debug menu (1000)
	static constexpr int32 ViewMappingPriority = 10;

	// Runtime State

	/// Settings passed to Open
	UPROPERTY(Transient)
	FAtlantisViewControlSettings ActiveSettings;

	/// Blocking input component pushed while open
	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> InputComponent;

	/// Player whose input was taken over
	TWeakObjectPtr<APlayerController> InputPlayerController;

	/// Gameplay contexts this view restricted, so only those are given back
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputMappingContext>> RestrictedContexts;

	/// Global time dilation before FreezeWorld
	float SavedTimeDilation = 1.f;

	/// Current zoom scale
	float ZoomScale = 1.f;

	/// Rotate Hold Action is held
	bool bRotateHeld = false;

	/// Rotate and zoom input are listened to
	bool bRotateAndZoomEnabled = true;

	/// Between Open and Close
	bool bOpen = false;
};
