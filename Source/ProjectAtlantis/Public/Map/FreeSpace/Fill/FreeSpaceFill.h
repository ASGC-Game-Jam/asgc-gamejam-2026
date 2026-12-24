// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Map/FreeSpace/Fill/FreeSpaceRules.h"

class FFreeSpaceGrid;
class FFreeSpaceProbe;
class FFreeSpaceStreaming;
class FFreeSpaceWater;
struct FFreeSpaceSettings;

/// Flood fill that finds the open space the player can reach and writes it into the grid
///
/// The fill grows outward from seed points, one cube at a time, and only spreads through
/// the cubes its rules (FFreeSpaceRules) let it reach. Cubes in parts of the level that
/// haven't streamed in wait until something streams in
class PROJECTATLANTIS_API FFreeSpaceFill
{
public:
	// Lifecycle

	/// Starts a fresh fill. The grid and the helpers must outlive it
	///
	/// @param InGrid Grid the fill writes
	/// @param InProbe Tells solid cubes from empty ones
	/// @param InStreaming Tells which parts of the level have streamed in
	/// @param InWater Tells water from air
	/// @param InSettings Reach and limits
	/// @param InSafetyMin Lowest cube the fill may classify
	/// @param InSafetyMax Highest cube the fill may classify
	void Start(
		FFreeSpaceGrid& InGrid,
		FFreeSpaceProbe& InProbe,
		FFreeSpaceStreaming& InStreaming,
		const FFreeSpaceWater& InWater,
		const FFreeSpaceSettings& InSettings,
		const FIntVector& InSafetyMin,
		const FIntVector& InSafetyMax
	);

	// Control

	/// Step budget that lets the fill run until it is complete
	static constexpr double NoTimeLimit = -1.0;

	/// Starts the fill again from a world point the grid doesn't know yet. A point whose part of
	/// the level hasn't streamed in is tried again on Resume
	///
	/// @param WorldLocation Point the player can reach
	void AddSeed(const FVector& WorldLocation);

	/// Classifies queued cubes until the time budget runs out
	///
	/// @param BudgetSeconds Wall-clock time allowed, negative (NoTimeLimit) for no limit
	void Step(double BudgetSeconds);

	/// Something streamed in or out: waiting cubes and seeds get another try
	void Resume();

	// Queries

	/// True when nothing loaded and reachable is left to classify
	bool IsComplete() const { return QueueHead >= Queue.Num(); }

	/// Lowest cube the fill may classify
	const FIntVector& GetSafetyMin() const { return Rules.GetSafetyMin(); }

	/// Highest cube the fill may classify
	const FIntVector& GetSafetyMax() const { return Rules.GetSafetyMax(); }

	// Stats

	/// Times the fill reached the safety box
	int32 GetSafetyBoxHits() const { return SafetyBoxHits; }

	/// Cubes waiting for streaming
	int32 GetWaitingCount() const { return Waiting.Num(); }

	/// Time spent filling
	double GetFillSeconds() const { return FillSeconds; }

	/// Steps the fill ran in
	int32 GetFillSteps() const { return FillSteps; }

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

	/// Classifies the neighbours a queued cube spreads to: all six faces, or only the one below when
	/// falling. A cube with neighbours waiting for streaming is kept to spread again on Resume
	///
	/// @param From Cube being spread from, a copy because spreading adds to the queue
	void SpreadFrom(FQueuedCell From);

	/// Classifies one neighbour of a queued cube and queues it if it spreads further
	///
	/// @param FromCell Cube being spread from
	/// @param Offset Direction to the neighbour
	/// @return True if the neighbour waits for streaming
	bool VisitNeighbour(
		const FIntVector& FromCell,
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

	/// Drops processed entries from the front of the queue so it doesn't grow forever
	void CompactQueue();

	// Runtime State

	/// Grid the fill writes
	FFreeSpaceGrid* Grid = nullptr;

	/// Decides what each reached cube is
	FFreeSpaceRules Rules;

	/// The fill stops after classifying this many cubes
	int32 MaxCells = 0;

	/// Free cubes waiting to spread, read from QueueHead
	TArray<FQueuedCell> Queue;

	/// Next queue entry to process
	int32 QueueHead = 0;

	/// Cubes with neighbours in not-yet-loaded space, spread again on Resume
	TArray<FQueuedCell> Waiting;

	/// Seed points whose part of the level hadn't streamed in yet
	TArray<FVector> PendingSeeds;

	// Stats

	/// Times the fill reached the safety box
	int32 SafetyBoxHits = 0;

	/// Time spent filling
	double FillSeconds = 0.0;

	/// Steps the fill ran in
	int32 FillSteps = 0;
};
