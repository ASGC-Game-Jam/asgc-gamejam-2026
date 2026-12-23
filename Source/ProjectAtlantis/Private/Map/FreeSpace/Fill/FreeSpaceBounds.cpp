// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Fill/FreeSpaceBounds.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Map/FreeSpace/FreeSpaceLog.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"

// Queries

FBox FFreeSpaceBounds::Measure(
	const UWorld& World,
	const FFreeSpaceSettings& Settings,
	ECollisionChannel Channel)
{
	FBox Bounds(ForceInit);

	// Every solid that blocks the seeker and is loaded now

	for (TActorIterator<AActor> It(&World); It; ++It)
	{
		It->ForEachComponent<UPrimitiveComponent>(false, [&Settings, Channel, &Bounds](const UPrimitiveComponent* Component)
		{
			if (Settings.IsSolidClass(*Component) && Component->IsQueryCollisionEnabled()
				&& Component->GetCollisionResponseToChannel(Channel) == ECR_Block)
			{
				Bounds += Component->Bounds.GetBox();
			}
		});
	}

	// Streamed worlds also cover the content of every cell that can stream in later

	const UWorldPartition* Partition = World.GetWorldPartition();
	if (Partition && Partition->IsStreamingEnabled() && Partition->RuntimeHash)
	{
		const FBox LoadedBounds = Bounds;
		Partition->RuntimeHash->ForEachStreamingCells([&Bounds](const UWorldPartitionRuntimeCell* Cell)
		{
			if (Cell && Cell->IsSpatiallyLoaded() && !Cell->GetIsHLOD() && Cell->GetContentBounds().IsValid)
			{
				Bounds += Cell->GetContentBounds();
			}
			return true;
		});
		UE_LOG(LogFreeSpace, Log, TEXT("Free-space bounds: loaded solids %s, with streaming cells %s"),
			*LoadedBounds.ToString(), *Bounds.ToString());
	}

	return Bounds;
}
