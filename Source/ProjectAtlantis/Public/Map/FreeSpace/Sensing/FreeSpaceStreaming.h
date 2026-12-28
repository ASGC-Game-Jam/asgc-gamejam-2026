// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class FFreeSpaceGrid;
class UWorld;
class UWorldPartition;
class UWorldPartitionRuntimeCell;

/// Tells whether the part of a streamed level around a grid cube has streamed in
///
/// A cube counts as loaded when every World Partition cell with content inside it is active.
/// The cells that touch each grid chunk are looked up once; their states are read live.
/// Worlds without streaming are always loaded
class PROJECTATLANTIS_API FFreeSpaceStreaming
{
public:
	// Lifecycle

	/// Forgets every lookup and reads the world's streaming setup
	///
	/// @param World World whose streaming is asked about
	void Reset(const UWorld& World);

	// Queries

	/// True if the part of the level holding the cube has streamed in
	///
	/// @param Grid Grid the cube belongs to
	/// @param Cell Cube to ask about
	/// @return True if loaded
	bool IsLoaded(
		const FFreeSpaceGrid& Grid,
		const FIntVector& Cell
	);

	/// True if every part of the level from the cube straight down to a height has streamed in
	///
	/// @param Grid Grid the cube belongs to
	/// @param Cell Top cube of the column
	/// @param BottomZ Lowest cube Z of the column
	/// @return True if the whole column is loaded
	bool IsColumnLoaded(
		const FFreeSpaceGrid& Grid,
		const FIntVector& Cell,
		int32 BottomZ
	);

private:
	// Streaming

	/// Streaming cells of one chunk
	using FRuntimeCellList = TArray<TWeakObjectPtr<const UWorldPartitionRuntimeCell>>;

	/// True if every streaming cell of the chunk whose content touches the box is active
	///
	/// @param Grid Grid the chunk belongs to
	/// @param Chunk Chunk holding the box
	/// @param Box World box to check
	/// @return True if loaded
	bool IsBoxLoaded(
		const FFreeSpaceGrid& Grid,
		const FIntVector& Chunk,
		const FBox& Box
	);

	/// Streaming cells whose content touches the chunk, looked up on first use
	///
	/// @param Grid Grid the chunk belongs to
	/// @param Chunk Chunk to look up
	/// @return The chunk's streaming cells
	const FRuntimeCellList& GetChunkCells(
		const FFreeSpaceGrid& Grid,
		const FIntVector& Chunk
	);

	// Runtime State

	/// World Partition of a streamed world, null when nothing streams
	TWeakObjectPtr<const UWorldPartition> Partition;

	/// Streaming cells whose content touches each chunk
	TMap<FIntVector, FRuntimeCellList> ChunkCells;
};
