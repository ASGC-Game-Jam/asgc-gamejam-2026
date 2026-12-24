// Copyright (c) 2026 ASGC

#include "Map/MapComponent.h"

#include "Core/AtlantisPlayerController.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Map/FreeSpace/Debug/FreeSpaceDebug.h"
#include "Map/FreeSpace/FreeSpaceSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogMap, Log, All);

// Lifecycle

UMapComponent::UMapComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMapComponent::BeginPlay()
{
	Super::BeginPlay();

	// The grid maps where this pawn can go

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		UE_LOG(LogMap, Warning, TEXT("%s must be on a pawn to build the map"), *GetName());
		return;
	}

	if (UFreeSpaceSubsystem* FreeSpace = GetWorld()->GetSubsystem<UFreeSpaceSubsystem>())
	{
		FreeSpace->RequestBuild(FreeSpaceSettings, *Pawn);
	}

	// The pawn can be possessed before or after this, so bind now and on every possession

	if (!MapAction || !MapMappingContext)
	{
		UE_LOG(LogMap, Warning, TEXT("%s: Map Action and Map Mapping Context must be set, the map button does nothing"), *GetName());
		return;
	}

	Pawn->ReceiveRestartedDelegate.AddUniqueDynamic(this, &UMapComponent::HandlePawnRestarted);
	BindInput(*Pawn);
}

// Map

void UMapComponent::ToggleMap()
{
	FFreeSpaceDebug::Toggle();
}

// Input

void UMapComponent::HandlePawnRestarted(APawn* Pawn)
{
	if (Pawn)
	{
		BindInput(*Pawn);
	}
}

void UMapComponent::BindInput(const APawn& Pawn)
{
	AAtlantisPlayerController* Controller = Cast<AAtlantisPlayerController>(Pawn.GetController());
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(Pawn.InputComponent);
	if (!Controller || !Controller->IsLocalController() || !Input)
	{
		return;
	}

	// The controller outlives the pawn, so a respawned pawn finds the context already there

	if (!Controller->GetCurrentMappingContexts().Contains(MapMappingContext))
	{
		Controller->AddControls(MapMappingContext);
	}

	if (BoundInputComponent != Input)
	{
		Input->BindAction(MapAction, ETriggerEvent::Started, this, &UMapComponent::ToggleMap);
		BoundInputComponent = Input;
	}
}
