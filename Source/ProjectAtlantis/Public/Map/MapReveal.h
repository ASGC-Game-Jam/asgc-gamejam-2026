// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class FFreeSpaceGrid;

/// The part of the free-space grid the player has seen, which is the part the map draws
///
/// A cube is revealed when it lies within a path distance of where the player has stood,
/// walking through free cubes only, so space on the other side of a wall stays hidden.
/// Walls next to revealed free cubes are revealed too, so the map can draw them.
/// Revealed cubes stay revealed for the whole level
class PROJECTATLANTIS_API FMapReveal
{
public:
	// Lifecycle

	/// Forgets everything revealed
	void Reset();

	// Control

	/// Reveals the free space around a point and the walls it touches
	///
	/// @param Grid Free-space grid to walk through
	/// @param WorldLocation Where the player stands
	/// @param MaxSteps How many cubes away from the start the walk goes
	/// @param OutNewCount Cubes revealed by this call that weren't revealed before
	/// @return False if there is no free cube at or right next to the point yet
	bool RevealAround(
		const FFreeSpaceGrid& Grid,
		const FVector& WorldLocation,
		int32 MaxSteps,
		int32& OutNewCount
	);

	// Queries

	/// True if the cube was revealed
	bool IsRevealed(const FIntVector& Cell) const { return Revealed.Contains(Cell); }

	/// Calls the visitor for every revealed cube
	void ForEachRevealed(TFunctionRef<void(const FIntVector&)> Visitor) const;

	/// Number of revealed cubes
	int32 GetRevealedCount() const { return Revealed.Num(); }

	/// Goes up every time a cube gets revealed, so users can tell when to rebuild what they derived from it
	uint32 GetVersion() const { return Version; }

private:
	// Reveal

	/// One walk out from the player
	struct FWalk
	{
		/// Grid walked through
		const FFreeSpaceGrid& Grid;

		/// How many cubes away from the start the walk goes
		int32 MaxSteps = 0;

		/// Free cubes still to spread from, each with its distance from the start in cubes
		TArray<TPair<FIntVector, int32>> Queue;

		/// Cubes already looked at
		TSet<FIntVector> Visited;

		/// Cubes revealed by this walk that weren't revealed before
		int32 NewCount = 0;
	};

	/// Looks at the six cubes around a free cube of the walk
	///
	/// @param Walk Walk in progress
	/// @param Cell Free cube to spread from
	/// @param Steps Its distance from the start in cubes
	void SpreadFrom(
		FWalk& Walk,
		FIntVector Cell,
		int32 Steps
	);

	/// Reveals a cube next to the walk: walls are revealed, free cubes are revealed and queued
	/// while the walk has steps left, anything else stops the walk there
	///
	/// @param Walk Walk in progress
	/// @param Neighbour Cube to look at
	/// @param Steps Distance from the start of the cube it was reached from
	void VisitNeighbour(
		FWalk& Walk,
		const FIntVector& Neighbour,
		int32 Steps
	);

	/// Adds a cube to the revealed set
	///
	/// @param Cell Cube to reveal
	/// @param OutNewCount Incremented when the cube wasn't revealed before
	void Add(
		const FIntVector& Cell,
		int32& OutNewCount
	);

	// Runtime State

	/// Revealed cubes
	TSet<FIntVector> Revealed;

	/// Change counter
	uint32 Version = 0;
};
