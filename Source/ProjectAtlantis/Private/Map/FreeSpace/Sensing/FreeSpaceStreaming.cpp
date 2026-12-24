// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"

#include "Engine/World.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/Fill/FreeSpaceLog.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

namespace FreeSpaceStreaming
{
	/// Shrinks each checked cube so streaming cells whose content only touches its faces don't count
	constexpr float FaceInset = 1.f;
}

// Lifecycle

void FFreeSpaceStreaming::Reset(const UWorld& World)
{
	const UWorldPartition* WorldPartition = World.GetWorldPartition();
	const bool bStreams = WorldPartition && WorldPartition->IsStreamingEnabled() && WorldPartition->RuntimeHash;
	Partition = bStreams ? WorldPartition : nullptr;
	ChunkCells.Reset();
}

// Queries

bool FFreeSpaceStreaming::IsLoaded(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Cell)
{
	// Content that only touches the cube's faces doesn't count

	const FVector Half(Grid.GetCubeSize() * 0.5f - FreeSpaceStreaming::FaceInset);
	const FVector Centre = Grid.CellToWorld(Cell);
	return IsBoxLoaded(Grid, FFreeSpaceGrid::CellToChunk(Cell), FBox(Centre - Half, Centre + Half));
}

bool FFreeSpaceStreaming::IsColumnLoaded(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Cell,
	int32 BottomZ)
{
	// The column from the cube's top down to the bottom cube's floor, one chunk at a time

	const FVector Half(Grid.GetCubeSize() * 0.5f);
	const FVector Top = Grid.CellToWorld(Cell) + Half;
	const FVector Bottom = Grid.CellToWorld(FIntVector(Cell.X, Cell.Y, BottomZ)) - Half;
	const FBox Column(Bottom, Top);

	const int32 BottomChunkZ = FFreeSpaceGrid::CellToChunk(FIntVector(Cell.X, Cell.Y, BottomZ)).Z;
	for (FIntVector Chunk = FFreeSpaceGrid::CellToChunk(Cell); Chunk.Z >= BottomChunkZ; --Chunk.Z)
	{
		if (!IsBoxLoaded(Grid, Chunk, Column))
		{
			return false;
		}
	}

	return true;
}

// Streaming

bool FFreeSpaceStreaming::IsBoxLoaded(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Chunk,
	const FBox& Box)
{
	// Without streaming everything is always loaded

	if (!Partition.IsValid())
	{
		return true;
	}

	for (const TWeakObjectPtr<const UWorldPartitionRuntimeCell>& WeakCell : GetChunkCells(Grid, Chunk))
	{
		const UWorldPartitionRuntimeCell* RuntimeCell = WeakCell.Get();
		if (RuntimeCell && RuntimeCell->GetContentBounds().Intersect(Box)
			&& RuntimeCell->GetCurrentState() != EWorldPartitionRuntimeCellState::Activated)
		{
			UE_LOG(LogFreeSpace, Verbose, TEXT("Free-space box %s waits for cell %s (state %d, content %s)"),
				*Box.GetCenter().ToString(), *RuntimeCell->GetDebugName(), static_cast<int32>(RuntimeCell->GetCurrentState()),
				*RuntimeCell->GetContentBounds().ToString());
			return false;
		}
	}

	return true;
}

const FFreeSpaceStreaming::FRuntimeCellList& FFreeSpaceStreaming::GetChunkCells(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Chunk)
{
	if (const FRuntimeCellList* Known = ChunkCells.Find(Chunk))
	{
		return *Known;
	}

	FRuntimeCellList& RuntimeCells = ChunkCells.Add(Chunk);
	const UWorldPartition* WorldPartition = Partition.Get();
	if (!WorldPartition || !WorldPartition->RuntimeHash)
	{
		return RuntimeCells;
	}

	// Cells with content inside the chunk. HLOD cells only stand in for real cells from afar, so they never count

	const FVector ChunkCentre = Grid.ChunkToWorld(Chunk);
	const FVector ChunkHalf(Grid.GetCubeSize() * FFreeSpaceGrid::ChunkSize * 0.5f);
	const FBox ChunkBox(ChunkCentre - ChunkHalf, ChunkCentre + ChunkHalf);

	FWorldPartitionStreamingQuerySource Query(ChunkCentre);
	Query.Radius = ChunkHalf.Size();
	Query.bUseGridLoadingRange = false;

	WorldPartition->RuntimeHash->ForEachStreamingCellsQuery(Query, [&RuntimeCells, &ChunkBox](const UWorldPartitionRuntimeCell* RuntimeCell)
	{
		if (RuntimeCell && !RuntimeCell->GetIsHLOD() && !RuntimeCell->GetIsCustomHLODPlaceholderCell()
			&& RuntimeCell->GetContentBounds().IsValid && RuntimeCell->GetContentBounds().Intersect(ChunkBox))
		{
			RuntimeCells.Add(RuntimeCell);
		}
		return true;
	});

	return RuntimeCells;
}
