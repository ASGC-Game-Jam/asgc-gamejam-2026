// Copyright (c) 2026 ASGC

#include "Map/MapReveal.h"

#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceNeighbours.h"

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

	// The player's cube can be a wall when they stand close to rock, so the walk may start next to it

	FIntVector Start;
	if (!Grid.FindFreeNear(Grid.WorldToCell(WorldLocation), Start))
	{
		return false;
	}

	// Breadth-first walk through free cubes, so every cube is reached by its shortest path

	FWalk Walk{Grid, MaxSteps};
	Walk.Queue.Emplace(Start, 0);
	Walk.Visited.Add(Start);
	Add(Start, Walk.NewCount);

	for (int32 Head = 0; Head < Walk.Queue.Num(); ++Head)
	{
		SpreadFrom(Walk, Walk.Queue[Head].Key, Walk.Queue[Head].Value);
	}

	OutNewCount = Walk.NewCount;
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

void FMapReveal::SpreadFrom(
	FWalk& Walk,
	FIntVector Cell,
	int32 Steps)
{
	for (const FIntVector& Offset : FreeSpaceNeighbours::Faces)
	{
		VisitNeighbour(Walk, Cell + Offset, Steps);
	}
}

void FMapReveal::VisitNeighbour(
	FWalk& Walk,
	const FIntVector& Neighbour,
	int32 Steps)
{
	if (Walk.Visited.Contains(Neighbour))
	{
		return;
	}

	// Walls are revealed but never walked through, even from the last ring of the walk

	if (Walk.Grid.GetCell(Neighbour) == EFreeSpaceCell::Wall)
	{
		Walk.Visited.Add(Neighbour);
		Add(Neighbour, Walk.NewCount);
		return;
	}

	// Free cubes carry the walk on until it runs out of steps; anything else stops it

	if (Walk.Grid.IsFree(Neighbour) && Steps < Walk.MaxSteps)
	{
		Walk.Visited.Add(Neighbour);
		Add(Neighbour, Walk.NewCount);
		Walk.Queue.Emplace(Neighbour, Steps + 1);
	}
}

void FMapReveal::Add(
	const FIntVector& Cell,
	int32& OutNewCount)
{
	bool bAlreadyRevealed = false;
	Revealed.Add(Cell, &bAlreadyRevealed);
	OutNewCount += bAlreadyRevealed ? 0 : 1;
}
