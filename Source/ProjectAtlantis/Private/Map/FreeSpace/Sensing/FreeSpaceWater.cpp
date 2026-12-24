// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Sensing/FreeSpaceWater.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/DefaultPhysicsVolume.h"
#include "GameFramework/PhysicsVolume.h"

// Lifecycle

void FFreeSpaceWater::Gather(const UWorld& World)
{
	// The default volume fills the whole world and never holds water the player swims in

	Volumes.Reset();
	for (TActorIterator<APhysicsVolume> It(&World); It; ++It)
	{
		if (It->bWaterVolume && !It->IsA<ADefaultPhysicsVolume>())
		{
			Volumes.Add(*It);
		}
	}
}

// Queries

bool FFreeSpaceWater::IsInWater(const FVector& WorldLocation) const
{
	return Volumes.ContainsByPredicate([&WorldLocation](const TWeakObjectPtr<const APhysicsVolume>& Volume)
	{
		return Volume.IsValid() && Volume->EncompassesPoint(WorldLocation);
	});
}
