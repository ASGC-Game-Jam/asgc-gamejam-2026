// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "FreeSpaceGrid.generated.h"

/// What one cube of the free-space grid holds
UENUM(BlueprintType)
enum class EFreeSpaceCell : uint8
{
	Unknown,    // Not classified yet
	Wall,       // Something solid fills part of the cube
	FreeWater,  // Empty, inside a water volume, reachable
	FreeAir,    // Empty air the player can reach or see from where they stand
	OutOfReach, // Empty air too high above any ground to matter
	Outside,    // Empty, but nothing solid anywhere below it: open space around the level
	NotLoaded   // Its part of the level hasn't streamed in yet
};

/// Sparse 3D grid of cubes saying where the open space the player can reach is
///
/// Cubes are stored in chunks that only exist once something inside them is classified,
/// so memory grows with the explored space, not with the level size
class PROJECTATLANTIS_API FFreeSpaceGrid
{
public:
	// Lifecycle

	/// Clears the grid and sets its layout
	///
	/// @param InOrigin World point where cube (0, 0, 0) starts
	/// @param InCubeSize Edge length of one cube
	void Reset(
		const FVector& InOrigin,
		float InCubeSize
	);

	// Queries

	/// Cube that holds a world point
	FIntVector WorldToCell(const FVector& WorldLocation) const;

	/// Centre of a cube in world space
	FVector CellToWorld(const FIntVector& Cell) const;

	/// State of a cube, Unknown if it was never classified
	EFreeSpaceCell GetCell(const FIntVector& Cell) const;

	/// State of the cube holding a world point
	EFreeSpaceCell GetCellAt(const FVector& WorldLocation) const { return GetCell(WorldToCell(WorldLocation)); }

	/// True if the cube is reachable open space (water or air)
	bool IsFree(const FIntVector& Cell) const;

	/// True if the state is reachable open space (water or air)
	static bool IsFreeState(EFreeSpaceCell State)
	{
		return State == EFreeSpaceCell::FreeWater || State == EFreeSpaceCell::FreeAir;
	}

	/// Closest free cube to a cube: the cube itself or one of the 26 cubes touching it
	///
	/// @param Cell Cube to search around
	/// @param OutCell Free cube found
	/// @return False if neither the cube nor any cube touching it is free
	bool FindFreeNear(
		const FIntVector& Cell,
		FIntVector& OutCell
	) const;

	/// Calls the visitor for every classified cube
	void ForEachCell(TFunctionRef<void(const FIntVector&, EFreeSpaceCell)> Visitor) const;

	/// Number of classified cubes
	int32 GetClassifiedCount() const { return ClassifiedCount; }

	/// Lowest and highest cube Z (in cubes) that hold free space
	///
	/// @param OutMinZ Lowest cube Z holding free space
	/// @param OutMaxZ Highest cube Z holding free space
	/// @return False when the grid holds no free space yet
	bool GetFreeHeightRange(
		int32& OutMinZ,
		int32& OutMaxZ
	) const;

	/// Goes up every time a cube changes, so users can tell when to rebuild what they derived from it
	uint32 GetVersion() const { return Version; }

	/// Edge length of one cube
	float GetCubeSize() const { return CubeSize; }

	/// Chunk that holds a cube
	static FIntVector CellToChunk(const FIntVector& Cell);

	/// Centre of a chunk in world space
	FVector ChunkToWorld(const FIntVector& Chunk) const;

	/// Cubes along one edge of a chunk
	static constexpr int32 ChunkSize = 16;

	// Control

	/// Sets the state of a cube
	///
	/// @param Cell Cube to change
	/// @param State New state
	void SetCell(
		const FIntVector& Cell,
		EFreeSpaceCell State
	);

private:
	// Storage

	/// One block of ChunkSize³ cubes
	struct FChunk
	{
		/// Cube states, indexed by LocalIndex
		TArray<uint8> Cells;
	};

	/// Cubes in one chunk
	static constexpr int32 CellsPerChunk = ChunkSize * ChunkSize * ChunkSize;

	/// Index of a cube inside its chunk
	static int32 LocalIndex(const FIntVector& Cell);

	/// Chunks that hold at least one classified cube
	TMap<FIntVector, FChunk> Chunks;

	/// World point where cube (0, 0, 0) starts
	FVector Origin = FVector::ZeroVector;

	/// Edge length of one cube
	float CubeSize = 1.f;

	/// Number of classified cubes
	int32 ClassifiedCount = 0;

	/// Lowest cube Z holding free space
	int32 FreeMinZ = TNumericLimits<int32>::Max();

	/// Highest cube Z holding free space
	int32 FreeMaxZ = TNumericLimits<int32>::Lowest();

	/// Change counter
	uint32 Version = 0;
};
