// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

struct FFreeSpaceSettings;
class UWorld;

/// Measures the level the free-space fill must stay inside
struct PROJECTATLANTIS_API FFreeSpaceBounds
{
	// Queries

	/// Bounds of every loaded solid that blocks the seeker and, in streamed worlds, of the
	/// content of every cell that can stream in later
	///
	/// @param World World to measure
	/// @param Settings Solid component types
	/// @param Channel Collision channel of the seeker
	/// @return Invalid box when the world has no solid geometry
	static FBox Measure(
		const UWorld& World,
		const FFreeSpaceSettings& Settings,
		ECollisionChannel Channel
	);
};
