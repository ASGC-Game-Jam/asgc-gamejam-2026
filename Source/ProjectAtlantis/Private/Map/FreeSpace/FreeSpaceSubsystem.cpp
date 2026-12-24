// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/FreeSpaceSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Map/FreeSpace/Debug/FreeSpaceDebug.h"
#include "Map/FreeSpace/Fill/FreeSpaceBounds.h"
#include "Map/FreeSpace/Fill/FreeSpaceLog.h"

DEFINE_LOG_CATEGORY(LogFreeSpace);

namespace FreeSpaceSubsystem
{
	/// Collision type of the seeker's root, which decides what blocks it
	ECollisionChannel GetSeekerChannel(const APawn& Seeker)
	{
		const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Seeker.GetRootComponent());
		return Root ? Root->GetCollisionObjectType() : ECC_Pawn;
	}
}

// Lifecycle

void UFreeSpaceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UFreeSpaceSubsystem::HandleLevelsChanged);
	LevelRemovedHandle = FWorldDelegates::LevelRemovedFromWorld.AddUObject(this, &UFreeSpaceSubsystem::HandleLevelsChanged);
}

void UFreeSpaceSubsystem::Deinitialize()
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	FWorldDelegates::LevelRemovedFromWorld.Remove(LevelRemovedHandle);
	Super::Deinitialize();
}

bool UFreeSpaceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UFreeSpaceSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bHasGrid)
	{
		return;
	}

	// Streaming changed: pick up new water and let the fill continue

	if (bLevelsChanged)
	{
		bLevelsChanged = false;
		Water.Gather(*GetWorld());
		Fill.Resume();
	}

	// Fill a little each frame, then report once it runs dry

	if (!Fill.IsComplete())
	{
		Fill.Step(Settings.FrameBudgetMs / 1000.0);
	}
	else if (Grid.GetVersion() != LoggedVersion)
	{
		LoggedVersion = Grid.GetVersion();
		FFreeSpaceDebug::LogStats(Grid, Probe, Fill);
	}

	FFreeSpaceDebug::Draw(*GetWorld(), Grid, Fill, Settings.DebugDrawRadius);
}

TStatId UFreeSpaceSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFreeSpaceSubsystem, STATGROUP_Tickables);
}

// Build

bool UFreeSpaceSubsystem::RequestBuild(
	const FFreeSpaceSettings& InSettings,
	const APawn& Seeker)
{
	const FVector SeekerLocation = Seeker.GetActorLocation();

	// A grid already exists: only make sure the seeker's spot is part of it

	if (bHasGrid)
	{
		Fill.AddSeed(SeekerLocation);
		return true;
	}

	if (!InSettings.IsValid())
	{
		UE_LOG(LogFreeSpace, Warning,
			TEXT("Free space can't be built: Cube Size, Max Cells, Frame Budget and Solid Component Classes must be set"));
		return false;
	}

	// Solid means "blocks the seeker", so the seeker's collision type is the probe channel

	Settings = InSettings;
	const ECollisionChannel Channel = FreeSpaceSubsystem::GetSeekerChannel(Seeker);

	// The fill never leaves the level bounds plus a margin

	const UWorld& World = *GetWorld();
	const FBox Bounds = FFreeSpaceBounds::Measure(World, Settings, Channel);
	if (!Bounds.IsValid)
	{
		UE_LOG(LogFreeSpace, Warning, TEXT("Free space can't be built: no solid geometry found to bound the level"));
		return false;
	}

	StartBuild(World, Channel, Bounds);
	Fill.AddSeed(SeekerLocation);
	return true;
}

void UFreeSpaceSubsystem::StartBuild(
	const UWorld& World,
	ECollisionChannel Channel,
	const FBox& Bounds)
{
	// Fresh grid aligned to the world origin, and fresh helpers

	Grid.Reset(FVector::ZeroVector, Settings.CubeSize);
	Probe.Reset(World, Settings, Channel);
	Streaming.Reset(World);
	Water.Gather(World);

	// The fill stays inside the bounds plus the safety margin

	const FVector Margin(Settings.SafetyMarginCubes * Settings.CubeSize);
	const FIntVector SafetyMin = Grid.WorldToCell(Bounds.Min - Margin);
	const FIntVector SafetyMax = Grid.WorldToCell(Bounds.Max + Margin);
	Fill.Start(Grid, Probe, Streaming, Water, Settings, SafetyMin, SafetyMax);
	UE_LOG(LogFreeSpace, Log, TEXT("Free-space safety box %s, %s cubes"),
		*Bounds.ToString(), *(SafetyMax - SafetyMin + FIntVector(1)).ToString());

	bHasGrid = true;
}

void UFreeSpaceSubsystem::AddSeed(const FVector& WorldLocation)
{
	if (bHasGrid)
	{
		Fill.AddSeed(WorldLocation);
	}
}

void UFreeSpaceSubsystem::FinishBuild()
{
	if (bHasGrid && !Fill.IsComplete())
	{
		Fill.Step(FFreeSpaceFill::NoTimeLimit);
	}
}

// Setup

void UFreeSpaceSubsystem::HandleLevelsChanged(
	ULevel* Level,
	UWorld* World)
{
	if (World == GetWorld())
	{
		bLevelsChanged = true;
	}
}
