// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"

class FFreeSpaceGrid;
class FFreeSpaceProbe;
class FFreeSpaceStreaming;
class FFreeSpaceWater;

/// Flood fill that finds the open space the player can reach and writes it into the grid
///
/// The fill grows outward from seed points, one cube at a time, and only spreads through
/// empty cubes the player can reach:
/// - it never leaves the safety box around the level
/// - empty space with nothing solid below it is outside the level
/// - water is reachable everywhere
/// - air is reachable up to the climb height above ground or water, and shown up to the shown height
/// Cubes in parts of the level that haven't streamed in wait until something streams in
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

	/// Starts the fill again from a world point the grid doesn't know yet. A point whose part of
	/// the level hasn't streamed in is tried again on Resume
	///
	/// @param WorldLocation Point the player can reach
	void AddSeed(const FVector& WorldLocation);

	/// Classifies queued cubes until the time budget runs out
	///
	/// @param BudgetSeconds Wall-clock time allowed, negative for no limit
	void Step(double BudgetSeconds);

	/// Something streamed in or out: waiting cubes and seeds get another try
	void Resume();

	// Queries

	/// True when nothing loaded and reachable is left to classify
	bool IsComplete() const { return QueueHead >= Queue.Num(); }

	/// Lowest cube the fill may classify
	const FIntVector& GetSafetyMin() const { return SafetyMin; }

	/// Highest cube the fill may classify
	const FIntVector& GetSafetyMax() const { return SafetyMax; }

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

	/// Classifies the neighbours a queued cube spreads to: all six faces, or only the one below when falling
	///
	/// @param From Cube being spread from
	void SpreadFrom(const FQueuedCell& From);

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

	/// Marks a cube as waiting for its part of the level and keeps the cube it was reached from
	///
	/// @param Cell Cube that can't be classified yet
	/// @param From Queued cube that reached it, spread again on Resume
	void WaitForStreaming(
		const FIntVector& Cell,
		const FQueuedCell& From
	);

	/// Height of open air below a cube down to ground or a water surface
	///
	/// @param Cell Air cube to measure from
	/// @param OutHeight Distance from the cube's bottom to the support, or a huge value if none is close
	/// @return False if the search reached space that hasn't streamed in before finding support
	bool MeasureSupportHeight(
		const FIntVector& Cell,
		float& OutHeight
	);

	/// True if the cube is inside the safety box
	bool IsInsideSafetyBox(const FIntVector& Cell) const;

	// Runtime State

	/// Grid the fill writes
	FFreeSpaceGrid* Grid = nullptr;

	/// Tells solid cubes from empty ones
	FFreeSpaceProbe* Probe = nullptr;

	/// Tells which parts of the level have streamed in
	FFreeSpaceStreaming* Streaming = nullptr;

	/// Tells water from air
	const FFreeSpaceWater* Water = nullptr;

	/// Reach and limits
	FFreeSpaceSettings Settings;

	/// Lowest and highest cube the fill may classify
	FIntVector SafetyMin = FIntVector::ZeroValue;
	FIntVector SafetyMax = FIntVector::ZeroValue;

	/// Free cubes waiting to spread, read from QueueHead
	TArray<FQueuedCell> Queue;

	/// Next queue entry to process
	int32 QueueHead = 0;

	/// Cubes that hit not-yet-loaded space, spread again on Resume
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
