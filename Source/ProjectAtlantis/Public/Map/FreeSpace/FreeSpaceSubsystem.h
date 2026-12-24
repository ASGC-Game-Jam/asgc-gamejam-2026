// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/FreeSpace/Fill/FreeSpaceFill.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"
#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"
#include "Map/FreeSpace/Sensing/FreeSpaceWater.h"
#include "FreeSpaceSubsystem.generated.h"

class APawn;
class ULevel;

/// Finds the open space the player can reach and keeps it in a grid anyone can query
///
/// The grid is built once per level by a flood fill from the player (FFreeSpaceFill), a little
/// every frame in the background. Parts of the level that haven't streamed in wait and are
/// filled in when they load; cubes are kept when their part of the level unloads. This
/// subsystem only owns the pieces and drives them
UCLASS()
class PROJECTATLANTIS_API UFreeSpaceSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// Lifecycle

	/// Hooks into levels streaming in and out
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/// Unhooks from level streaming
	virtual void Deinitialize() override;

	/// Exists only in game and PIE worlds
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/// Fills a little of the grid within the frame budget and draws the debug view
	virtual void Tick(float DeltaTime) override;

	/// Stat the tick is counted under
	virtual TStatId GetStatId() const override;

	// Build

	/// Starts building the grid from where the seeker stands. Once a grid exists, only adds a
	/// new seed if the seeker stands somewhere the grid doesn't know yet
	///
	/// @param InSettings How the grid is built
	/// @param Seeker Pawn whose reach is mapped; its collision type decides what is solid
	/// @return False if the settings are incomplete or no level bounds were found
	bool RequestBuild(
		const FFreeSpaceSettings& InSettings,
		const APawn& Seeker
	);

	/// Starts the fill again from a world point the grid doesn't know yet. Ignored before RequestBuild
	///
	/// @param WorldLocation Point the player can reach
	void AddSeed(const FVector& WorldLocation);

	/// Runs the fill until everything loaded and reachable is classified, in this frame
	void FinishBuild();

	// Queries

	/// The grid built so far
	const FFreeSpaceGrid& GetGrid() const { return Grid; }

	/// True once a build started
	bool HasGrid() const { return bHasGrid; }

	/// True when nothing loaded and reachable is left to classify
	bool IsBuildComplete() const { return bHasGrid && Fill.IsComplete(); }

private:
	// Build

	/// Resets the grid and the helpers and starts the fill inside the level bounds plus the safety margin
	///
	/// @param World World to build in
	/// @param Channel Collision channel of the seeker
	/// @param Bounds Level bounds the fill stays inside
	void StartBuild(
		const UWorld& World,
		ECollisionChannel Channel,
		const FBox& Bounds
	);

	// Setup

	/// Something streamed in or out: the fill resumes
	///
	/// @param Level Level added or removed
	/// @param World World it belongs to
	void HandleLevelsChanged(
		ULevel* Level,
		UWorld* World
	);

	// Runtime State

	/// The free-space grid
	FFreeSpaceGrid Grid;

	/// Settings of the current build
	UPROPERTY()
	FFreeSpaceSettings Settings;

	/// Tells solid cubes from empty ones
	FFreeSpaceProbe Probe;

	/// Tells which parts of the level have streamed in
	FFreeSpaceStreaming Streaming;

	/// Tells water from air
	FFreeSpaceWater Water;

	/// Flood fill that writes the grid
	FFreeSpaceFill Fill;

	/// Handle of the level-added hook
	FDelegateHandle LevelAddedHandle;

	/// Handle of the level-removed hook
	FDelegateHandle LevelRemovedHandle;

	/// Something streamed in or out since the last tick
	bool bLevelsChanged = false;

	/// A build was requested
	bool bHasGrid = false;

	/// Grid version the build numbers were last logged for
	uint32 LoggedVersion = 0;
};
