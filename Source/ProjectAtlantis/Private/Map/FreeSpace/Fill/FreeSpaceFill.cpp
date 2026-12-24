// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Fill/FreeSpaceFill.h"

#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/Fill/FreeSpaceLog.h"
#include "Map/FreeSpace/FreeSpaceNeighbours.h"

namespace FreeSpaceFill
{
	/// Straight down
	const FIntVector Down(0, 0, -1);
}

// Lifecycle

void FFreeSpaceFill::Start(
	FFreeSpaceGrid& InGrid,
	FFreeSpaceProbe& InProbe,
	FFreeSpaceStreaming& InStreaming,
	const FFreeSpaceWater& InWater,
	const FFreeSpaceSettings& InSettings,
	const FIntVector& InSafetyMin,
	const FIntVector& InSafetyMax)
{
	Grid = &InGrid;
	Rules.Start(InGrid, InProbe, InStreaming, InWater, InSettings, InSafetyMin, InSafetyMax);
	MaxCells = InSettings.MaxCells;

	Queue.Reset();
	QueueHead = 0;
	Waiting.Reset();
	PendingSeeds.Reset();
	SafetyBoxHits = 0;
	FillSeconds = 0.0;
	FillSteps = 0;
}

// Control

void FFreeSpaceFill::AddSeed(const FVector& WorldLocation)
{
	if (!Grid)
	{
		return;
	}

	// The seeker's own cube can be blocked by nearby rock, so try its neighbors too, closest first.
	// Known free space next to the spot means the fill already covers it

	const FIntVector Start = Grid->WorldToCell(WorldLocation);
	bool bAnyNotLoaded = false;
	for (const FIntVector& Offset : FreeSpaceNeighbours::NearestFirst)
	{
		const FIntVector Cell = Start + Offset;
		const EFreeSpaceSeed Found = Rules.ClassifySeed(Cell);
		if (Found == EFreeSpaceSeed::AlreadyFree)
		{
			return;
		}

		if (Found == EFreeSpaceSeed::NotLoaded)
		{
			bAnyNotLoaded = true;
			continue;
		}

		if (Found == EFreeSpaceSeed::Unusable)
		{
			continue;
		}

		Seed(Cell, Found == EFreeSpaceSeed::Water);
		return;
	}

	// The spot may only be waiting for its part of the level to stream in

	if (bAnyNotLoaded)
	{
		PendingSeeds.Add(WorldLocation);
		UE_LOG(LogFreeSpace, Log, TEXT("Free-space seed at %s waits for streaming"), *WorldLocation.ToString());
		return;
	}

	UE_LOG(LogFreeSpace, Warning, TEXT("No free cube near %s to start the free-space fill from"), *WorldLocation.ToString());
}

void FFreeSpaceFill::Step(double BudgetSeconds)
{
	if (!Grid)
	{
		return;
	}

	const double StartTime = FPlatformTime::Seconds();

	while (QueueHead < Queue.Num())
	{
		// Runaway guard

		if (Grid->GetClassifiedCount() >= MaxCells)
		{
			UE_LOG(LogFreeSpace, Warning, TEXT("Free-space fill stopped at Max Cells (%d)"), MaxCells);
			QueueHead = Queue.Num();
			break;
		}

		// Spread the oldest queued cube, so the fill grows outward from the seed

		SpreadFrom(Queue[QueueHead++]);

		if (BudgetSeconds >= 0.0 && FPlatformTime::Seconds() - StartTime > BudgetSeconds)
		{
			break;
		}
	}

	CompactQueue();

	FillSeconds += FPlatformTime::Seconds() - StartTime;
	++FillSteps;
}

void FFreeSpaceFill::Resume()
{
	// Cubes that waited spread again

	Queue.Append(Waiting);
	Waiting.Reset();

	// Seeds that waited are tried again; one that still waits goes back on the list

	const TArray<FVector> Seeds = MoveTemp(PendingSeeds);
	for (const FVector& SeedLocation : Seeds)
	{
		AddSeed(SeedLocation);
	}
}

// Fill

void FFreeSpaceFill::SpreadFrom(FQueuedCell From)
{
	// Falling cubes only look down, the rest look at all six faces

	bool bWaits = false;
	if (From.Spread == ESpread::DownOnly)
	{
		bWaits = VisitNeighbour(From.Cell, FreeSpaceFill::Down);
	}
	else
	{
		for (const FIntVector& Offset : FreeSpaceNeighbours::Faces)
		{
			bWaits |= VisitNeighbour(From.Cell, Offset);
		}
	}

	// Spread again once streaming changes, however many of its neighbours wait

	if (bWaits)
	{
		Waiting.Add(From);
	}
}

bool FFreeSpaceFill::VisitNeighbour(
	const FIntVector& FromCell,
	const FIntVector& Offset)
{
	const FIntVector Cell = FromCell + Offset;

	switch (Rules.Classify(Cell, Offset))
	{
	case EFreeSpaceVisit::SafetyBoxHit:
		++SafetyBoxHits;
		return false;

	case EFreeSpaceVisit::Wait:
		return true;

	case EFreeSpaceVisit::SpreadAll:
		Queue.Add({ Cell, ESpread::All });
		return false;

	case EFreeSpaceVisit::SpreadDown:
		Queue.Add({ Cell, ESpread::DownOnly });
		return false;

	default:
		return false;
	}
}

void FFreeSpaceFill::Seed(const FIntVector& Cell,bool bInWater)
{
	Grid->SetCell(Cell, bInWater ? EFreeSpaceCell::FreeWater : EFreeSpaceCell::FreeAir);
	Queue.Add({ Cell, ESpread::All });
}

void FFreeSpaceFill::CompactQueue()
{
	// Everything processed: start over at the front, keeping the memory

	if (QueueHead >= Queue.Num())
	{
		Queue.Reset();
		QueueHead = 0;
		return;
	}

	// More than half processed: move the rest to the front

	if (QueueHead > Queue.Num() / 2)
	{
		Queue.RemoveAt(0, QueueHead, EAllowShrinking::No);
		QueueHead = 0;
	}
}
