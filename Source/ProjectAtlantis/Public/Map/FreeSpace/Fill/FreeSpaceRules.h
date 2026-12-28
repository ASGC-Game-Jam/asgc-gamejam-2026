// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"

class FFreeSpaceGrid;
class FFreeSpaceProbe;
class FFreeSpaceStreaming;
class FFreeSpaceWater;

/// What the fill does with a cube after the rules looked at it
enum class EFreeSpaceVisit : uint8
{
	Done,         // Classified before, or classified as space the fill doesn't spread from
	SafetyBoxHit, // Outside the safety box, left alone
	Wait,         // Its part of the level hasn't streamed in yet
	SpreadAll,    // Reachable: spreads in all six directions
	SpreadDown    // Falling through high air: spreads only downward
};

/// What a cube near a seed point turned out to be
enum class EFreeSpaceSeed : uint8
{
	AlreadyFree, // Known free space, nothing to seed
	Unusable,    // Solid, or outside the safety box
	NotLoaded,   // Its part of the level hasn't streamed in yet
	Water,       // Empty and inside water
	Air          // Empty air
};

/// The stop rules of the free-space fill: decide what one cube is and write it into the grid
///
/// - the fill never leaves the safety box around the level
/// - empty space with nothing solid below it is outside the level
/// - water is reachable everywhere
/// - air is reachable up to the climb height above ground or water, and shown up to the shown height
/// Cubes in parts of the level that haven't streamed in are marked as waiting
class PROJECTATLANTIS_API FFreeSpaceRules
{
public:
	// Lifecycle

	/// Sets what the rules look at. The grid and the helpers must outlive the rules
	///
	/// @param InGrid Grid the rules write
	/// @param InProbe Tells solid cubes from empty ones
	/// @param InStreaming Tells which parts of the level have streamed in
	/// @param InWater Tells water from air
	/// @param InSettings Reach and limits
	/// @param InSafetyMin Lowest cube the rules may classify
	/// @param InSafetyMax Highest cube the rules may classify
	void Start(
		FFreeSpaceGrid& InGrid,
		FFreeSpaceProbe& InProbe,
		FFreeSpaceStreaming& InStreaming,
		const FFreeSpaceWater& InWater,
		const FFreeSpaceSettings& InSettings,
		const FIntVector& InSafetyMin,
		const FIntVector& InSafetyMax
	);

	// Rules

	/// Classifies a cube the fill reached from a free neighbour and writes it into the grid
	///
	/// @param Cell Cube to classify
	/// @param Offset Direction from the free neighbour to the cube
	/// @return How the fill carries on from the cube
	EFreeSpaceVisit Classify(
		const FIntVector& Cell,
		const FIntVector& Offset
	);

	/// Tells whether a cube can start the fill. Writes nothing
	///
	/// @param Cell Cube near the seed point
	/// @return What the cube is
	EFreeSpaceSeed ClassifySeed(const FIntVector& Cell);

	// Queries

	/// Lowest cube the rules may classify
	const FIntVector& GetSafetyMin() const { return SafetyMin; }

	/// Highest cube the rules may classify
	const FIntVector& GetSafetyMax() const { return SafetyMax; }

private:
	// Rules

	/// Classifies a cube that holds nothing solid: outside the level, water or air
	///
	/// @param Cell Empty cube to classify
	/// @param Offset Direction from the free neighbour to the cube
	/// @return How the fill carries on from the cube
	EFreeSpaceVisit ClassifyEmpty(
		const FIntVector& Cell,
		const FIntVector& Offset
	);

	/// Classifies an empty cube above ground as reachable, shown or out-of-reach air
	///
	/// @param Cell Air cube to classify
	/// @param Offset Direction from the free neighbour to the cube
	/// @return How the fill carries on from the cube
	EFreeSpaceVisit ClassifyAir(
		const FIntVector& Cell,
		const FIntVector& Offset
	);

	/// Marks a cube as waiting for its part of the level to stream in
	///
	/// @param Cell Cube that can't be classified yet
	/// @return Always Wait
	EFreeSpaceVisit WaitForStreaming(const FIntVector& Cell);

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

	/// Grid the rules write
	FFreeSpaceGrid* Grid = nullptr;

	/// Tells solid cubes from empty ones
	FFreeSpaceProbe* Probe = nullptr;

	/// Tells which parts of the level have streamed in
	FFreeSpaceStreaming* Streaming = nullptr;

	/// Tells water from air
	const FFreeSpaceWater* Water = nullptr;

	/// Reach and limits
	FFreeSpaceSettings Settings;

	/// Lowest cube the rules may classify
	FIntVector SafetyMin = FIntVector::ZeroValue;

	/// Highest cube the rules may classify
	FIntVector SafetyMax = FIntVector::ZeroValue;

	/// World height of the safety box's bottom face, where the search for a floor stops
	double SafetyBottomZ = 0.0;
};
