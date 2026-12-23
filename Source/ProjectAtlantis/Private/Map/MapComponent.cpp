// Copyright (c) 2026 ASGC

#include "Map/MapComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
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

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		UE_LOG(LogMap, Warning, TEXT("%s must be on a pawn to build the map"), *GetName());
		return;
	}

	if (UFreeSpaceSubsystem* FreeSpace = GetWorld()->GetSubsystem<UFreeSpaceSubsystem>())
	{
		FreeSpace->RequestBuild(FreeSpaceSettings, *Pawn);
	}
}
