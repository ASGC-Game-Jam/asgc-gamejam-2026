// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class APhysicsVolume;
class UWorld;

/// Knows where the water is: inside physics volumes marked as water, the same rule the player's swimming uses
///
/// A world without water volumes has no water at all
class PROJECTATLANTIS_API FFreeSpaceWater
{
public:
	// Lifecycle

	/// Collects the water volumes of every loaded level
	///
	/// @param World World to look in
	void Gather(const UWorld& World);

	// Queries

	/// True if the point is inside a water volume
	bool IsInWater(const FVector& WorldLocation) const;

private:
	// Runtime State

	/// Water volumes of the loaded levels
	TArray<TWeakObjectPtr<const APhysicsVolume>> Volumes;
};
