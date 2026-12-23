// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/FreeSpaceGrid.h"

#include "Map/FreeSpace/FreeSpaceNeighbours.h"

// Lifecycle

void FFreeSpaceGrid::Reset(
	const FVector& InOrigin,
	float InCubeSize)
{
	Chunks.Reset();
	Origin = InOrigin;
	CubeSize = InCubeSize;
	ClassifiedCount = 0;
	FreeMinZ = TNumericLimits<int32>::Max();
	FreeMaxZ = TNumericLimits<int32>::Lowest();
	++Version;
}

// Queries

FIntVector FFreeSpaceGrid::WorldToCell(const FVector& WorldLocation) const
{
	const FVector Local = (WorldLocation - Origin) / CubeSize;
	return FIntVector(FMath::FloorToInt(Local.X), FMath::FloorToInt(Local.Y), FMath::FloorToInt(Local.Z));
}

FVector FFreeSpaceGrid::CellToWorld(const FIntVector& Cell) const
{
	return Origin + (FVector(Cell) + FVector(0.5)) * CubeSize;
}

EFreeSpaceCell FFreeSpaceGrid::GetCell(const FIntVector& Cell) const
{
	const FChunk* Chunk = Chunks.Find(CellToChunk(Cell));
	return Chunk ? static_cast<EFreeSpaceCell>(Chunk->Cells[LocalIndex(Cell)]) : EFreeSpaceCell::Unknown;
}

bool FFreeSpaceGrid::IsFree(const FIntVector& Cell) const
{
	const EFreeSpaceCell State = GetCell(Cell);
	return State == EFreeSpaceCell::FreeWater || State == EFreeSpaceCell::FreeAir;
}

bool FFreeSpaceGrid::FindFreeNear(
	const FIntVector& Cell,
	FIntVector& OutCell) const
{
	for (const FIntVector& Offset : FreeSpaceNeighbours::NearestFirst)
	{
		if (IsFree(Cell + Offset))
		{
			OutCell = Cell + Offset;
			return true;
		}
	}
	return false;
}

void FFreeSpaceGrid::ForEachCell(TFunctionRef<void(const FIntVector&, EFreeSpaceCell)> Visitor) const
{
	for (const TPair<FIntVector, FChunk>& Pair : Chunks)
	{
		const FIntVector Base = Pair.Key * ChunkSize;
		for (int32 Index = 0; Index < ChunkSize * ChunkSize * ChunkSize; ++Index)
		{
			const EFreeSpaceCell State = static_cast<EFreeSpaceCell>(Pair.Value.Cells[Index]);
			if (State != EFreeSpaceCell::Unknown)
			{
				const FIntVector Local(Index % ChunkSize, (Index / ChunkSize) % ChunkSize, Index / (ChunkSize * ChunkSize));
				Visitor(Base + Local, State);
			}
		}
	}
}

bool FFreeSpaceGrid::GetFreeHeightRange(
	int32& OutMinZ,
	int32& OutMaxZ) const
{
	OutMinZ = FreeMinZ;
	OutMaxZ = FreeMaxZ;
	return FreeMinZ <= FreeMaxZ;
}

FIntVector FFreeSpaceGrid::CellToChunk(const FIntVector& Cell)
{
	// Floor division so negative cubes land in the right chunk

	auto FloorDiv = [](int32 Value) { return Value >= 0 ? Value / ChunkSize : (Value - ChunkSize + 1) / ChunkSize; };
	return FIntVector(FloorDiv(Cell.X), FloorDiv(Cell.Y), FloorDiv(Cell.Z));
}

FVector FFreeSpaceGrid::ChunkToWorld(const FIntVector& Chunk) const
{
	return Origin + (FVector(Chunk) + FVector(0.5)) * (CubeSize * ChunkSize);
}

// Control

void FFreeSpaceGrid::SetCell(const FIntVector& Cell, EFreeSpaceCell State)
{
	// Chunks are created on first write

	FChunk& Chunk = Chunks.FindOrAdd(CellToChunk(Cell));
	if (Chunk.Cells.IsEmpty())
	{
		Chunk.Cells.SetNumZeroed(ChunkSize * ChunkSize * ChunkSize);
	}

	uint8& Stored = Chunk.Cells[LocalIndex(Cell)];
	const EFreeSpaceCell Previous = static_cast<EFreeSpaceCell>(Stored);
	if (Previous == State)
	{
		return;
	}

	// Keep the counters in step with the change

	ClassifiedCount += (Previous == EFreeSpaceCell::Unknown ? 1 : 0) - (State == EFreeSpaceCell::Unknown ? 1 : 0);
	if (State == EFreeSpaceCell::FreeWater || State == EFreeSpaceCell::FreeAir)
	{
		FreeMinZ = FMath::Min(FreeMinZ, Cell.Z);
		FreeMaxZ = FMath::Max(FreeMaxZ, Cell.Z);
	}

	Stored = static_cast<uint8>(State);
	++Version;
}

// Storage

int32 FFreeSpaceGrid::LocalIndex(const FIntVector& Cell)
{
	const FIntVector Local = Cell - CellToChunk(Cell) * ChunkSize;
	return Local.X + Local.Y * ChunkSize + Local.Z * ChunkSize * ChunkSize;
}
