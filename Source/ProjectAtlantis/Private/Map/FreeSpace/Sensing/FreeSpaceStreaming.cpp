// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"

#include "Engine/World.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceLog.h"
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

	for (const TWeakObjectPtr<const UWorldPartitionRuntimeCell>& StreamingCell : GetChunkCells(Grid, Chunk))
	{
		const UWorldPartitionRuntimeCell* Cell = StreamingCell.Get();
		if (Cell && Cell->GetContentBounds().Intersect(Box)
			&& Cell->GetCurrentState() != EWorldPartitionRuntimeCellState::Activated)
		{
			UE_LOG(LogFreeSpace, Verbose, TEXT("Free-space box %s waits for cell %s (state %d, content %s)"),
				*Box.GetCenter().ToString(), *Cell->GetDebugName(), static_cast<int32>(Cell->GetCurrentState()),
				*Cell->GetContentBounds().ToString());
			return false;
		}
	}

	return true;
}

const TArray<TWeakObjectPtr<const UWorldPartitionRuntimeCell>>& FFreeSpaceStreaming::GetChunkCells(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Chunk)
{
	if (const TArray<TWeakObjectPtr<const UWorldPartitionRuntimeCell>>* Known = ChunkCells.Find(Chunk))
	{
		return *Known;
	}

	TArray<TWeakObjectPtr<const UWorldPartitionRuntimeCell>>& Cells = ChunkCells.Add(Chunk);
	const UWorldPartition* WorldPartition = Partition.Get();
	if (!WorldPartition || !WorldPartition->RuntimeHash)
	{
		return Cells;
	}

	// Cells with content inside the chunk. HLOD cells only stand in for real cells from afar, so they never count

	const FVector ChunkCentre = Grid.ChunkToWorld(Chunk);
	const FVector ChunkHalf(Grid.GetCubeSize() * FFreeSpaceGrid::ChunkSize * 0.5f);
	const FBox ChunkBox(ChunkCentre - ChunkHalf, ChunkCentre + ChunkHalf);

	FWorldPartitionStreamingQuerySource Query(ChunkCentre);
	Query.Radius = ChunkHalf.Size();
	Query.bUseGridLoadingRange = false;

	WorldPartition->RuntimeHash->ForEachStreamingCellsQuery(Query, [&Cells, &ChunkBox](const UWorldPartitionRuntimeCell* Cell)
	{
		if (Cell && !Cell->GetIsHLOD() && !Cell->GetIsCustomHLODPlaceholderCell()
			&& Cell->GetContentBounds().IsValid && Cell->GetContentBounds().Intersect(ChunkBox))
		{
			Cells.Add(Cell);
		}
		return true;
	});

	return Cells;
}
