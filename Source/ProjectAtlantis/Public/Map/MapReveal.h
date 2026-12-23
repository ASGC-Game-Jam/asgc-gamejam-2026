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

	/// Free cube the walk starts from: the cube holding the point, or the closest free neighbour
	///
	/// @param Grid Free-space grid to look in
	/// @param WorldLocation Where the player stands
	/// @param OutCell Cube found
	/// @return False if neither the cube nor any of its neighbours is free
	static bool FindStart(
		const FFreeSpaceGrid& Grid,
		const FVector& WorldLocation,
		FIntVector& OutCell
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
