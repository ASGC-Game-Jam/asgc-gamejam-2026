// Copyright (c) 2026 ASGC

#include "Controls/ViewControls.h"

#include "Core/AtlantisPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisViewControls, Log, All);

// Lifecycle

bool UAtlantisViewControls::Open(
	APlayerController& PlayerController,
	const FAtlantisViewControlSettings& Settings)
{
	if (bOpen)
	{
		return false;
	}

	// Without these the player could never leave the view

	if (!Settings.MappingContext || !Settings.CloseAction)
	{
		UE_LOG(LogAtlantisViewControls, Warning,
			TEXT("%s: Mapping Context or Close Action not set, refusing to open (the player could never close it)"),
			*GetPathName());
		return false;
	}

	ActiveSettings = Settings;
	ZoomScale = 1.f;
	bRotateAndZoomEnabled = true;
	bOpen = true;

	PushInput(PlayerController);
	FreezeWorld();
	return true;
}

void UAtlantisViewControls::Close()
{
	if (!bOpen)
	{
		return;
	}

	PopInput();
	UnfreezeWorld();
	bOpen = false;
}

// Setup

void UAtlantisViewControls::PushInput(APlayerController& PlayerController)
{
	// Blocking, so bindings below it that no mapping context covers (raw key events) don't fire while the view is open

	InputComponent = NewObject<UEnhancedInputComponent>(&PlayerController, UEnhancedInputComponent::StaticClass(), NAME_None, RF_Transient);
	InputComponent->bBlockInput = true;
	InputComponent->BindAction(ActiveSettings.CloseAction, ETriggerEvent::Started, this, &UAtlantisViewControls::HandleClose);

	// Rotation, optionally gated by a hold

	if (ActiveSettings.RotateAction)
	{
		if (ActiveSettings.RotateHoldAction)
		{
			InputComponent->BindAction(ActiveSettings.RotateHoldAction, ETriggerEvent::Started, this, &UAtlantisViewControls::HandleRotateHoldStarted);
			InputComponent->BindAction(ActiveSettings.RotateHoldAction, ETriggerEvent::Completed, this, &UAtlantisViewControls::HandleRotateHoldCompleted);
		}
		InputComponent->BindAction(ActiveSettings.RotateAction, ETriggerEvent::Triggered, this, &UAtlantisViewControls::HandleRotate);
	}

	if (ActiveSettings.ZoomAction)
	{
		InputComponent->BindAction(ActiveSettings.ZoomAction, ETriggerEvent::Triggered, this, &UAtlantisViewControls::HandleZoom);
	}

	PlayerController.PushInputComponent(InputComponent);
	InputPlayerController = &PlayerController;
	bRotateHeld = false;

	AddMappingContexts(PlayerController);
}

void UAtlantisViewControls::PopInput()
{
	if (APlayerController* PlayerController = InputPlayerController.Get())
	{
		RemoveMappingContexts(*PlayerController);

		if (InputComponent)
		{
			PlayerController->PopInputComponent(InputComponent);
		}
	}

	InputComponent = nullptr;
	InputPlayerController.Reset();
	RestrictedContexts.Reset();
	bRotateHeld = false;
}

void UAtlantisViewControls::AddMappingContexts(APlayerController& PlayerController)
{
	AAtlantisPlayerController* AtlantisController = Cast<AAtlantisPlayerController>(&PlayerController);
	if (!AtlantisController)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController.GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(ActiveSettings.MappingContext, ViewMappingPriority);
		}
		return;
	}

	// The view's keys win over gameplay contexts that use the same keys

	AtlantisController->AddControls(ActiveSettings.MappingContext, ViewMappingPriority);

	// Only active contexts are restricted: unrestricting one that wasn't active would turn it on

	RestrictedContexts.Reset();
	for (UInputMappingContext* MappingContext : ActiveSettings.RestrictedMappingContexts)
	{
		if (MappingContext && AtlantisController->GetCurrentMappingContexts().Contains(MappingContext))
		{
			AtlantisController->RestrictControls(GetFName(), MappingContext);
			RestrictedContexts.Add(MappingContext);
		}
	}
}

void UAtlantisViewControls::RemoveMappingContexts(APlayerController& PlayerController)
{
	AAtlantisPlayerController* AtlantisController = Cast<AAtlantisPlayerController>(&PlayerController);
	if (!AtlantisController)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController.GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(ActiveSettings.MappingContext);
		}
		return;
	}

	for (UInputMappingContext* MappingContext : RestrictedContexts)
	{
		AtlantisController->UnrestrictControls(GetFName(), MappingContext);
	}
	AtlantisController->RemoveControls(ActiveSettings.MappingContext);
}

void UAtlantisViewControls::FreezeWorld()
{
	// The slowest the engine allows for this world

	SavedTimeDilation = UGameplayStatics::GetGlobalTimeDilation(this);
	UGameplayStatics::SetGlobalTimeDilation(this, GetWorld()->GetWorldSettings()->MinGlobalTimeDilation);
}

void UAtlantisViewControls::UnfreezeWorld()
{
	UGameplayStatics::SetGlobalTimeDilation(this, SavedTimeDilation);
}

// Input Handlers

void UAtlantisViewControls::HandleRotate(const FInputActionValue& Value)
{
	// A hold action, when set, gates rotation

	const bool bHoldSatisfied = !ActiveSettings.RotateHoldAction || bRotateHeld;
	if (!bRotateAndZoomEnabled || !bHoldSatisfied)
	{
		return;
	}

	OnRotated.Broadcast(Value.Get<FVector2D>() * ActiveSettings.RotationSpeed);
}

void UAtlantisViewControls::HandleZoom(const FInputActionValue& Value)
{
	if (!bRotateAndZoomEnabled)
	{
		return;
	}

	ZoomScale = FMath::Clamp(ZoomScale - Value.Get<float>() * ActiveSettings.ZoomSpeed,
		ActiveSettings.MinZoomScale, ActiveSettings.MaxZoomScale);
	OnZoomed.Broadcast(ZoomScale);
}
