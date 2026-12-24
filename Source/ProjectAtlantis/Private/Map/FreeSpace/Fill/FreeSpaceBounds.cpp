// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Fill/FreeSpaceBounds.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Map/FreeSpace/Fill/FreeSpaceLog.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"

namespace FreeSpaceBounds
{
	/// Adds the solids of one actor that block the seeker
	///
	/// @param Actor Actor to look at
	/// @param Settings Solid component types
	/// @param Channel Collision channel of the seeker
	/// @param Bounds Box that grows to hold the solids
	void AddActorSolids(
		const AActor& Actor,
		const FFreeSpaceSettings& Settings,
		ECollisionChannel Channel,
		FBox& Bounds)
	{
		Actor.ForEachComponent<UPrimitiveComponent>(false, [&Settings, Channel, &Bounds](const UPrimitiveComponent* Component)
		{
			if (Settings.IsSolidClass(*Component) && Component->IsQueryCollisionEnabled()
				&& Component->GetCollisionResponseToChannel(Channel) == ECR_Block)
			{
				Bounds += Component->Bounds.GetBox();
			}
		});
	}

	/// Adds every loaded solid that blocks the seeker
	///
	/// @param World World to look in
	/// @param Settings Solid component types
	/// @param Channel Collision channel of the seeker
	/// @param Bounds Box that grows to hold the solids
	void AddLoadedSolids(
		const UWorld& World,
		const FFreeSpaceSettings& Settings,
		ECollisionChannel Channel,
		FBox& Bounds)
	{
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			AddActorSolids(**It, Settings, Channel, Bounds);
		}
	}

	/// Adds the content of every streaming cell that can stream in. HLOD cells only stand in for real cells
	///
	/// @param Partition World Partition of a streamed world
	/// @param Bounds Box that grows to hold the cells' content
	void AddStreamingCells(
		const UWorldPartition& Partition,
		FBox& Bounds)
	{
		Partition.RuntimeHash->ForEachStreamingCells([&Bounds](const UWorldPartitionRuntimeCell* RuntimeCell)
		{
			if (RuntimeCell && RuntimeCell->IsSpatiallyLoaded() && !RuntimeCell->GetIsHLOD()
				&& RuntimeCell->GetContentBounds().IsValid)
			{
				Bounds += RuntimeCell->GetContentBounds();
			}
			return true;
		});
	}
}

// Queries

FBox FFreeSpaceBounds::Measure(
	const UWorld& World,
	const FFreeSpaceSettings& Settings,
	ECollisionChannel Channel)
{
	// Every solid that blocks the seeker and is loaded now

	FBox Bounds(ForceInit);
	FreeSpaceBounds::AddLoadedSolids(World, Settings, Channel, Bounds);

	// Streamed worlds also cover the content of every cell that can stream in later

	const UWorldPartition* Partition = World.GetWorldPartition();
	if (Partition && Partition->IsStreamingEnabled() && Partition->RuntimeHash)
	{
		const FBox LoadedBounds = Bounds;
		FreeSpaceBounds::AddStreamingCells(*Partition, Bounds);
		UE_LOG(LogFreeSpace, Log, TEXT("Free-space bounds: loaded solids %s, with streaming cells %s"),
			*LoadedBounds.ToString(), *Bounds.ToString());
	}

	return Bounds;
}
