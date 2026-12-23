// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"

#include "Engine/World.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceLog.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

// Lifecycle

void FFreeSpaceStreaming::Reset(const UWorld& World)
{
	const UWorldPartition* WorldPartition = World.GetWorldPartition();
	const bool bStreams = WorldPartition && WorldPartition->IsStreamingEnabled() && WorldPartition->RuntimeHash;
	Partition = bStreams ? WorldPartition : nullptr;
	Forget();
}

void FFreeSpaceStreaming::Forget()
{
	LoadedChunks.Reset();
	UnloadedChunks.Reset();
}

// Queries

bool FFreeSpaceStreaming::IsLoaded(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Cell)
{
	// Without streaming everything is always loaded

	const UWorldPartition* WorldPartition = Partition.Get();
	if (!WorldPartition || !WorldPartition->RuntimeHash)
	{
		return true;
	}

	const FIntVector Chunk = FFreeSpaceGrid::CellToChunk(Cell);
	if (LoadedChunks.Contains(Chunk))
	{
		return true;
	}
	if (UnloadedChunks.Contains(Chunk))
	{
		return false;
	}

	// Every streaming cell with content inside the chunk must be active. HLOD cells only
	// stand in for real cells from afar, so they never count

	const FVector ChunkCentre = Grid.ChunkToWorld(Chunk);
	const FVector ChunkHalf(Grid.GetCubeSize() * FFreeSpaceGrid::ChunkSize * 0.5f);
	const FBox ChunkBox(ChunkCentre - ChunkHalf, ChunkCentre + ChunkHalf);

	FWorldPartitionStreamingQuerySource Query(ChunkCentre);
	Query.Radius = ChunkHalf.Size();
	Query.bUseGridLoadingRange = false;

	bool bLoaded = true;
	WorldPartition->RuntimeHash->ForEachStreamingCellsQuery(Query, [&](const UWorldPartitionRuntimeCell* StreamingCell)
	{
		const bool bCounts = StreamingCell
			&& !StreamingCell->GetIsHLOD()
			&& !StreamingCell->GetIsCustomHLODPlaceholderCell()
			&& StreamingCell->GetContentBounds().IsValid
			&& StreamingCell->GetContentBounds().Intersect(ChunkBox);
		if (bCounts && StreamingCell->GetCurrentState() != EWorldPartitionRuntimeCellState::Activated)
		{
			UE_LOG(LogFreeSpace, Verbose, TEXT("Free-space chunk %s waits for cell %s (state %d)"),
				*Chunk.ToString(), *StreamingCell->GetDebugName(), static_cast<int32>(StreamingCell->GetCurrentState()));
			bLoaded = false;
			return false;
		}
		return true;
	});

	(bLoaded ? LoadedChunks : UnloadedChunks).Add(Chunk);
	return bLoaded;
}

bool FFreeSpaceStreaming::IsColumnLoaded(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Cell,
	int32 BottomZ)
{
	// One question per chunk on the way down

	for (FIntVector Below = Cell; Below.Z >= BottomZ; Below.Z -= FFreeSpaceGrid::ChunkSize)
	{
		if (!IsLoaded(Grid, Below))
		{
			return false;
		}
	}

	return IsLoaded(Grid, FIntVector(Cell.X, Cell.Y, BottomZ));
}
