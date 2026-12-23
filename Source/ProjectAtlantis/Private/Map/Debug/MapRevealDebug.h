// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class FFreeSpaceGrid;
class FMapReveal;
class UWorld;

/// Debug view of what the map has revealed
struct FMapRevealDebug
{
	// Debug

	/// Draws the revealed cubes around a point when Atlantis.Map.DrawReveal is on
	///
	/// @param World World to draw in
	/// @param Grid Grid the cubes belong to
	/// @param Reveal Revealed cubes
	/// @param Centre Point to draw around
	/// @param Radius Distance around the point to draw
	/// @param LifeTime How long the boxes stay on screen
	static void Draw(
		const UWorld& World,
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		const FVector& Centre,
		float Radius,
		float LifeTime
	);
};
