// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"

class FFreeSpaceGrid;
class UPrimitiveComponent;
class UWorld;

/// Asks the physics scene whether grid cubes hold solid level geometry
///
/// Solid means a component of a solid type that blocks the seeker's collision channel, on an
/// actor the fill doesn't pass through. Characters never count. Each cube is probed once
class PROJECTATLANTIS_API FFreeSpaceProbe
{
public:
	// Lifecycle

	/// Forgets every probe result and sets what the probes look for
	///
	/// @param InWorld World to probe
	/// @param InSettings Cube size and the solid and pass-through rules
	/// @param InChannel Collision channel of the seeker
	void Reset(
		const UWorld& InWorld,
		const FFreeSpaceSettings& InSettings,
		ECollisionChannel InChannel
	);

	// Queries

	/// True if solid geometry fills part of the cube
	///
	/// @param Grid Grid the cube belongs to
	/// @param Cell Cube to probe
	/// @return True if blocked
	bool IsBlocked(
		const FFreeSpaceGrid& Grid,
		const FIntVector& Cell
	);

	/// True if solid geometry lies somewhere straight below a point
	///
	/// @param Start Point to look down from
	/// @param BottomZ World height where the search stops
	/// @return False when nothing solid is below, down to BottomZ
	bool HasFloorBelow(
		const FVector& Start,
		double BottomZ
	) const;

	// Stats

	/// Probes run since the last reset
	int32 GetProbeCount() const { return ProbeCount; }

	/// Time spent probing since the last reset
	double GetProbeSeconds() const { return ProbeSeconds; }

private:
	// Queries

	/// True if the component is level geometry: a solid type on an actor the fill doesn't pass through
	bool IsSolid(const UPrimitiveComponent& Component) const;

	// Runtime State

	/// World the probes run in
	TWeakObjectPtr<const UWorld> World;

	/// Cube size and the solid and pass-through rules
	FFreeSpaceSettings Settings;

	/// Collision channel of the seeker
	ECollisionChannel Channel = ECC_Pawn;

	/// Collision responses of every probe: characters never block
	FCollisionResponseParams Responses;

	/// Overlaps of the latest box probe, reused by every probe
	TArray<FOverlapResult> Overlaps;

	/// Probe result per probed cube, true if blocked
	TMap<FIntVector, bool> Results;

	/// Probes run since the last reset
	int32 ProbeCount = 0;

	/// Time spent probing since the last reset
	double ProbeSeconds = 0.0;
};
