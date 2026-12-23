// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "FreeSpaceSubsystem.generated.h"

class APawn;
class APhysicsVolume;
class ULevel;
class UPrimitiveComponent;

/// Finds the open space the player can reach and keeps it in a grid anyone can query
///
/// The grid is built once per level by a flood fill from the player: each cube is probed for
/// solid geometry, and the fill only spreads through empty cubes the player can reach. It runs
/// a little every frame in the background. Parts of the level that haven't streamed in wait
/// and are filled in when they load; cubes are kept when their part of the level unloads
UCLASS()
class PROJECTATLANTIS_API UFreeSpaceSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// Lifecycle

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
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
	bool IsBuildComplete() const { return bHasGrid && QueueHead >= Queue.Num(); }

private:
	// Fill

	/// How a queued cube spreads to its neighbours
	enum class ESpread : uint8
	{
		All,     // Reachable: spreads in all six directions
		DownOnly // Falling through high air: spreads only downward
	};

	/// A free cube waiting to spread
	struct FQueuedCell
	{
		/// Cube to spread from
		FIntVector Cell;

		/// Directions it spreads in
		ESpread Spread;
	};

	/// Classifies queued cubes until the time budget runs out
	///
	/// @param BudgetSeconds Wall-clock time allowed, negative for no limit
	void StepFill(double BudgetSeconds);

	/// Classifies one neighbour of a queued cube and queues it if it spreads further
	///
	/// @param From Cube being spread from
	/// @param Offset Direction to the neighbour
	void VisitNeighbour(
		const FQueuedCell& From,
		const FIntVector& Offset
	);

	/// Puts a free cube on the grid and in the queue
	///
	/// @param Cell Cube to start from
	/// @param bInWater True if the cube is inside water
	void Seed(
		const FIntVector& Cell,
		bool bInWater
	);

	/// Height of open air below a cube down to ground or a water surface
	///
	/// @param Cell Air cube to measure from
	/// @return Distance from the cube's bottom to the support, or a huge value if none is close
	float MeasureSupportHeight(const FIntVector& Cell);

	// Probes

	/// True if solid geometry fills part of the cube. Each cube is probed once
	bool IsBlocked(const FIntVector& Cell);

	/// True if solid geometry lies somewhere straight below the cube, down to the bottom of the safety box
	///
	/// @param Cell Empty cube to look down from
	/// @return False for open space around the level, such as water under or beside it
	bool HasFloorBelow(const FIntVector& Cell) const;

	/// True if the component is level geometry that blocks the seeker: a solid class on an actor the fill doesn't pass through
	bool IsSolid(const UPrimitiveComponent& Component) const;

	/// True if the point is inside a water volume
	bool IsInWater(const FVector& WorldLocation) const;

	/// True if the part of the level holding the cube has streamed in
	bool IsLoaded(const FIntVector& Cell);

	/// True if the cube is inside the safety box
	bool IsInsideSafetyBox(const FIntVector& Cell) const;

	// Setup

	/// Finds the level bounds the fill must stay inside
	///
	/// @return False if the world has no solid geometry to measure
	bool BuildSafetyBox();

	/// Collects the water volumes of every loaded level
	void GatherWaterVolumes();

	/// Something streamed in: the waiting frontier can continue
	///
	/// @param Level Level added
	/// @param World World it was added to
	void HandleLevelAdded(
		ULevel* Level,
		UWorld* World
	);

	// Debug

	/// Draws the grid around the player when Atlantis.Map.DrawFreeSpace is on
	void DrawDebug() const;

	/// Logs the build numbers once the fill runs dry
	void LogBuildStats();

	// Runtime State

	/// The free-space grid
	FFreeSpaceGrid Grid;

	/// Settings of the current build
	FFreeSpaceSettings Settings;

	/// Collision type of the seeker, used to probe for solids
	ECollisionChannel ProbeChannel = ECC_Pawn;

	/// Free cubes waiting to spread, read from QueueHead
	TArray<FQueuedCell> Queue;

	/// Next queue entry to process
	int32 QueueHead = 0;

	/// Cubes that hit not-yet-loaded space, spread again when something streams in
	TArray<FQueuedCell> Waiting;

	/// Probe result per probed cube, true if blocked
	TMap<FIntVector, bool> ProbeResults;

	/// Chunks known to be loaded
	TSet<FIntVector> LoadedChunks;

	/// Chunks found not loaded, checked again when something streams in
	TSet<FIntVector> UnloadedChunks;

	/// Water volumes of the loaded levels
	TArray<TWeakObjectPtr<APhysicsVolume>> WaterVolumes;

	/// Lowest and highest cube the fill may classify
	FIntVector SafetyMin = FIntVector::ZeroValue;
	FIntVector SafetyMax = FIntVector::ZeroValue;

	/// Handle of the level-added hook
	FDelegateHandle LevelAddedHandle;

	/// Something streamed in since the last tick
	bool bLevelsChanged = false;

	/// A build was requested
	bool bHasGrid = false;

	/// The stats of the current fill were logged
	bool bStatsLogged = false;

	// Stats

	/// Probes run so far
	int32 ProbeCount = 0;

	/// Time spent probing
	double ProbeSeconds = 0.0;

	/// Time spent filling
	double FillSeconds = 0.0;

	/// Frames the fill ran in
	int32 FillFrames = 0;

	/// Times the fill reached the safety box
	int32 SafetyBoxHits = 0;
};
