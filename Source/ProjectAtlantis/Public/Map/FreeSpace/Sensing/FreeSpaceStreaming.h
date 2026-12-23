// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

class FFreeSpaceGrid;
class UWorld;
class UWorldPartition;

/// Tells whether the part of a streamed level around a grid cube has streamed in
///
/// A chunk of the grid counts as loaded when every World Partition cell with content inside it
/// is active. Answers are kept per chunk until streaming changes. Worlds without streaming are
/// always loaded
class PROJECTATLANTIS_API FFreeSpaceStreaming
{
public:
	// Lifecycle

	/// Forgets every answer and reads the world's streaming setup
	///
	/// @param World World whose streaming is asked about
	void Reset(const UWorld& World);

	/// Forgets every answer, for when something streamed in or out
	void Forget();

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
	// Runtime State

	/// World Partition of a streamed world, null when nothing streams
	TWeakObjectPtr<const UWorldPartition> Partition;

	/// Chunks known to be loaded
	TSet<FIntVector> LoadedChunks;

	/// Chunks found not loaded
	TSet<FIntVector> UnloadedChunks;
};
