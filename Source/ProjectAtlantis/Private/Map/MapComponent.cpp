// Copyright (c) 2026 ASGC

#include "Map/MapComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformTime.h"
#include "Map/Debug/MapRevealDebug.h"
#include "Map/FreeSpace/FreeSpaceSubsystem.h"
#include "TimerManager.h"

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

	// The reveal follows the player for the whole level, map open or closed

	if (RevealDistance <= 0.f || RevealInterval <= 0.f)
	{
		UE_LOG(LogMap, Warning, TEXT("%s: Reveal Distance and Reveal Interval must be set, the map will stay empty"), *GetName());
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(RevealTimer, this, &UMapComponent::HandleRevealTimer, RevealInterval, true);
}

void UMapComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealTimer);
	}
	Super::EndPlay(EndPlayReason);
}

// Reveal

void UMapComponent::UpdateReveal()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const UFreeSpaceSubsystem* FreeSpace = GetWorld()->GetSubsystem<UFreeSpaceSubsystem>();
	if (!Pawn || !FreeSpace || !FreeSpace->HasGrid() || RevealDistance <= 0.f)
	{
		return;
	}

	// Nothing new to reveal while the player stays in the same cube and the grid stays the same

	const FFreeSpaceGrid& Grid = FreeSpace->GetGrid();
	const FVector Location = Pawn->GetActorLocation();
	const FIntVector Cell = Grid.WorldToCell(Location);
	if (bHasRevealed && Cell == LastRevealCell && Grid.GetVersion() == LastRevealGridVersion)
	{
		return;
	}

	bHasRevealed = true;
	LastRevealCell = Cell;
	LastRevealGridVersion = Grid.GetVersion();

	// Walk out from the player, the distance turned into cubes

	const double StartSeconds = FPlatformTime::Seconds();
	const int32 MaxSteps = FMath::CeilToInt(RevealDistance / Grid.GetCubeSize());
	int32 NewCount = 0;
	if (!Reveal.RevealAround(Grid, Location, MaxSteps, NewCount))
	{
		UE_LOG(LogMap, Verbose, TEXT("Reveal waiting: the grid hasn't reached the player's cube %s yet"), *Cell.ToString());
		return;
	}

	UE_LOG(LogMap, Verbose, TEXT("Revealed %d new cubes (%d total) in %.2f ms"),
		NewCount, Reveal.GetRevealedCount(), (FPlatformTime::Seconds() - StartSeconds) * 1e3);
}

void UMapComponent::HandleRevealTimer()
{
	UpdateReveal();

	const APawn* Pawn = Cast<APawn>(GetOwner());
	const UFreeSpaceSubsystem* FreeSpace = GetWorld()->GetSubsystem<UFreeSpaceSubsystem>();
	if (Pawn && FreeSpace && FreeSpace->HasGrid())
	{
		FMapRevealDebug::Draw(*GetWorld(), FreeSpace->GetGrid(), Reveal, Pawn->GetActorLocation(),
			FreeSpaceSettings.DebugDrawRadius, RevealInterval);
	}
}
