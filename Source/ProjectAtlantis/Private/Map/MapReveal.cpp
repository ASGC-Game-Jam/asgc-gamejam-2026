// Copyright (c) 2026 ASGC

#include "Map/MapReveal.h"

#include "Map/FreeSpace/FreeSpaceGrid.h"

namespace MapReveal
{
	/// The six face neighbours of a cube
	const FIntVector FaceOffsets[] = {
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1)
	};
}

// Lifecycle

void FMapReveal::Reset()
{
	Revealed.Reset();
	++Version;
}

// Control

bool FMapReveal::RevealAround(
	const FFreeSpaceGrid& Grid,
	const FVector& WorldLocation,
	int32 MaxSteps,
	int32& OutNewCount)
{
	OutNewCount = 0;

	FIntVector Start;
	if (!FindStart(Grid, WorldLocation, Start))
	{
		return false;
	}

	// Breadth-first walk through free cubes, each queue entry remembers how far it is from the start

	TArray<TPair<FIntVector, int32>> Queue;
	TSet<FIntVector> Visited;
	Queue.Emplace(Start, 0);
	Visited.Add(Start);
	Add(Start, OutNewCount);

	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		const FIntVector Cell = Queue[Head].Key;
		const int32 Steps = Queue[Head].Value;

		for (const FIntVector& Offset : MapReveal::FaceOffsets)
		{
			const FIntVector Neighbour = Cell + Offset;
			if (Visited.Contains(Neighbour))
			{
				continue;
			}

			// Walls are revealed but never walked through, even from the last ring of the walk

			const EFreeSpaceCell State = Grid.GetCell(Neighbour);
			if (State == EFreeSpaceCell::Wall)
			{
				Visited.Add(Neighbour);
				Add(Neighbour, OutNewCount);
				continue;
			}

			// Free cubes spread the walk until it runs out of steps; anything else stops it

			if (Grid.IsFree(Neighbour) && Steps < MaxSteps)
			{
				Visited.Add(Neighbour);
				Add(Neighbour, OutNewCount);
				Queue.Emplace(Neighbour, Steps + 1);
			}
		}
	}

	if (OutNewCount > 0)
	{
		++Version;
	}
	return true;
}

// Queries

void FMapReveal::ForEachRevealed(TFunctionRef<void(const FIntVector&)> Visitor) const
{
	for (const FIntVector& Cell : Revealed)
	{
		Visitor(Cell);
	}
}

// Reveal

bool FMapReveal::FindStart(
	const FFreeSpaceGrid& Grid,
	const FVector& WorldLocation,
	FIntVector& OutCell)
{
	const FIntVector Centre = Grid.WorldToCell(WorldLocation);
	if (Grid.IsFree(Centre))
	{
		OutCell = Centre;
		return true;
	}

	// The player's cube can be a wall when they stand close to rock, so try its neighbours, closest first

	TArray<FIntVector> Candidates;
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			for (int32 Z = -1; Z <= 1; ++Z)
			{
				Candidates.Add(Centre + FIntVector(X, Y, Z));
			}
		}
	}
	Candidates.Sort([&Centre](const FIntVector& A, const FIntVector& B)
	{
		return (A - Centre).Size() < (B - Centre).Size();
	});

	for (const FIntVector& Cell : Candidates)
	{
		if (Grid.IsFree(Cell))
		{
			OutCell = Cell;
			return true;
		}
	}
	return false;
}

void FMapReveal::Add(
	const FIntVector& Cell,
	int32& OutNewCount)
{
	bool bAlreadyRevealed = false;
	Revealed.Add(Cell, &bAlreadyRevealed);
	OutNewCount += bAlreadyRevealed ? 0 : 1;
}
