// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class FFreeSpaceFill;
class FFreeSpaceGrid;
class FFreeSpaceProbe;
class UWorld;

/// Debug view and build numbers of the free-space grid
struct FFreeSpaceDebug
{
	// Debug

	/// Turns the grid view on with every cube state, or off if it is on in any mode
	static void Toggle();

	/// Draws the grid around the player when Atlantis.Map.DrawFreeSpace is on
	///
	/// @param World World to draw in
	/// @param Grid Grid to draw
	/// @param Fill Fill that owns the safety box
	/// @param Radius Distance around the player to draw
	static void Draw(
		const UWorld& World,
		const FFreeSpaceGrid& Grid,
		const FFreeSpaceFill& Fill,
		float Radius
	);

	/// Logs cube counts per state, probe cost and fill time
	///
	/// @param Grid Grid to count
	/// @param Probe Probe that classified it
	/// @param Fill Fill that built it
	static void LogStats(
		const FFreeSpaceGrid& Grid,
		const FFreeSpaceProbe& Probe,
		const FFreeSpaceFill& Fill
	);
};
