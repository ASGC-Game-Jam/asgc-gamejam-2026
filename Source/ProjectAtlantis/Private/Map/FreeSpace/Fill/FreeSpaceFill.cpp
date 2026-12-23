// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Fill/FreeSpaceFill.h"

#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceLog.h"
#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"
#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"
#include "Map/FreeSpace/Sensing/FreeSpaceWater.h"

namespace FreeSpaceFill
{
	/// The six face neighbours of a cube
	const FIntVector NeighbourOffsets[] = {
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1)
	};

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
	Probe = &InProbe;
	Streaming = &InStreaming;
	Water = &InWater;
	Settings = InSettings;
	SafetyMin = InSafetyMin;
	SafetyMax = InSafetyMax;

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

	// Nothing to do when the spot is already known free space

	const FIntVector Start = Grid->WorldToCell(WorldLocation);
	if (Grid->IsFree(Start))
	{
		return;
	}

	// The seeker's own cube can be blocked by nearby rock, so try its neighbours too, closest first

	TArray<FIntVector> Candidates;
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			for (int32 Z = -1; Z <= 1; ++Z)
			{
				Candidates.Add(Start + FIntVector(X, Y, Z));
			}
		}
	}
	Candidates.Sort([&Start](const FIntVector& A, const FIntVector& B)
	{
		return (A - Start).Size() < (B - Start).Size();
	});

	bool bAnyNotLoaded = false;
	for (const FIntVector& Cell : Candidates)
	{
		const EFreeSpaceCell State = Grid->GetCell(Cell);
		if (State == EFreeSpaceCell::FreeAir || State == EFreeSpaceCell::FreeWater)
		{
			return;
		}

		if (State == EFreeSpaceCell::Wall || !IsInsideSafetyBox(Cell))
		{
			continue;
		}

		if (!Streaming->IsLoaded(*Grid, Cell))
		{
			bAnyNotLoaded = true;
			continue;
		}

		if (Probe->IsBlocked(*Grid, Cell))
		{
			continue;
		}

		Seed(Cell, Water->IsInWater(Grid->CellToWorld(Cell)));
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

		if (Grid->GetClassifiedCount() >= Settings.MaxCells)
		{
			UE_LOG(LogFreeSpace, Warning, TEXT("Free-space fill stopped at Max Cells (%d)"), Settings.MaxCells);
			QueueHead = Queue.Num();
			break;
		}

		// Spread the oldest queued cube, so the fill grows outward from the seed

		const FQueuedCell From = Queue[QueueHead++];
		if (From.Spread == ESpread::DownOnly)
		{
			VisitNeighbour(From, FreeSpaceFill::Down);
		}
		else
		{
			for (const FIntVector& Offset : FreeSpaceFill::NeighbourOffsets)
			{
				VisitNeighbour(From, Offset);
			}
		}

		if (BudgetSeconds >= 0.0 && FPlatformTime::Seconds() - StartTime > BudgetSeconds)
		{
			break;
		}
	}

	// Drop processed entries so the queue doesn't grow forever

	if (QueueHead >= Queue.Num())
	{
		Queue.Reset();
		QueueHead = 0;
	}
	else if (QueueHead > Queue.Num() / 2)
	{
		Queue.RemoveAt(0, QueueHead, EAllowShrinking::No);
		QueueHead = 0;
	}

	FillSeconds += FPlatformTime::Seconds() - StartTime;
	++FillSteps;
}

void FFreeSpaceFill::Resume()
{
	Queue.Append(Waiting);
	Waiting.Reset();

	const TArray<FVector> Seeds = MoveTemp(PendingSeeds);
	PendingSeeds.Reset();
	for (const FVector& SeedLocation : Seeds)
	{
		AddSeed(SeedLocation);
	}
}

// Fill

void FFreeSpaceFill::VisitNeighbour(
	const FQueuedCell& From,
	const FIntVector& Offset)
{
	const FIntVector Cell = From.Cell + Offset;

	// Classified cubes are final, only waiting ones get another look

	const EFreeSpaceCell State = Grid->GetCell(Cell);
	if (State != EFreeSpaceCell::Unknown && State != EFreeSpaceCell::NotLoaded)
	{
		return;
	}

	// Stop rule 1: never leave the level

	if (!IsInsideSafetyBox(Cell))
	{
		++SafetyBoxHits;
		return;
	}

	// Space that hasn't streamed in waits; the cube spreads again when something loads

	if (!Streaming->IsLoaded(*Grid, Cell))
	{
		WaitForStreaming(Cell, From);
		return;
	}

	if (Probe->IsBlocked(*Grid, Cell))
	{
		Grid->SetCell(Cell, EFreeSpaceCell::Wall);
		return;
	}

	// Empty space with nothing below it is open space around the level, never part of it.
	// A floor that hasn't streamed in yet can't be seen, so the cube waits for it

	const double BottomZ = Grid->CellToWorld(SafetyMin).Z - Grid->GetCubeSize() * 0.5f;
	if (!Probe->HasFloorBelow(Grid->CellToWorld(Cell), BottomZ))
	{
		if (Streaming->IsColumnLoaded(*Grid, Cell, SafetyMin.Z))
		{
			Grid->SetCell(Cell, EFreeSpaceCell::Outside);
		}
		else
		{
			WaitForStreaming(Cell, From);
		}
		return;
	}

	// Stop rule 2: water is reachable everywhere

	if (Water->IsInWater(Grid->CellToWorld(Cell)))
	{
		Grid->SetCell(Cell, EFreeSpaceCell::FreeWater);
		Queue.Add({ Cell, ESpread::All });
		return;
	}

	// Stop rule 3: air counts only close above ground or a water surface

	float SupportHeight = 0.f;
	if (!MeasureSupportHeight(Cell, SupportHeight))
	{
		WaitForStreaming(Cell, From);
		return;
	}

	const bool bReachable = SupportHeight <= Settings.ClimbHeight;
	const bool bShown = bReachable || SupportHeight <= Settings.ShownAirHeight;
	Grid->SetCell(Cell, bShown ? EFreeSpaceCell::FreeAir : EFreeSpaceCell::OutOfReach);

	if (bReachable)
	{
		Queue.Add({ Cell, ESpread::All });
	}
	else if (Offset.Z <= 0)
	{
		// Walking off a ledge or falling: keep dropping until something holds the player

		Queue.Add({ Cell, ESpread::DownOnly });
	}
}

void FFreeSpaceFill::Seed(
	const FIntVector& Cell,
	bool bInWater)
{
	Grid->SetCell(Cell, bInWater ? EFreeSpaceCell::FreeWater : EFreeSpaceCell::FreeAir);
	Queue.Add({ Cell, ESpread::All });
}

void FFreeSpaceFill::WaitForStreaming(
	const FIntVector& Cell,
	const FQueuedCell& From)
{
	Grid->SetCell(Cell, EFreeSpaceCell::NotLoaded);
	Waiting.Add(From);
}

bool FFreeSpaceFill::MeasureSupportHeight(
	const FIntVector& Cell,
	float& OutHeight)
{
	// Look down only as far as the reach settings care about

	const float ReachHeight = FMath::Max(Settings.ClimbHeight, Settings.ShownAirHeight);
	const int32 MaxSteps = FMath::CeilToInt(ReachHeight / Settings.CubeSize) + 1;

	for (int32 StepDown = 1; StepDown <= MaxSteps; ++StepDown)
	{
		const FIntVector Below = Cell - FIntVector(0, 0, StepDown);
		const EFreeSpaceCell Known = Grid->GetCell(Below);
		const bool bUnclassified = Known == EFreeSpaceCell::Unknown || Known == EFreeSpaceCell::NotLoaded;

		// Ground below that hasn't streamed in can't be measured yet

		if (bUnclassified && !Streaming->IsLoaded(*Grid, Below))
		{
			return false;
		}

		// Ground or a water surface holds the player

		const bool bSupport = Known == EFreeSpaceCell::Wall
			|| Known == EFreeSpaceCell::FreeWater
			|| (bUnclassified && (Probe->IsBlocked(*Grid, Below) || Water->IsInWater(Grid->CellToWorld(Below))));

		if (bSupport)
		{
			OutHeight = (StepDown - 1) * Settings.CubeSize;
			return true;
		}
	}

	OutHeight = TNumericLimits<float>::Max();
	return true;
}

bool FFreeSpaceFill::IsInsideSafetyBox(const FIntVector& Cell) const
{
	return Cell.X >= SafetyMin.X && Cell.Y >= SafetyMin.Y && Cell.Z >= SafetyMin.Z
		&& Cell.X <= SafetyMax.X && Cell.Y <= SafetyMax.Y && Cell.Z <= SafetyMax.Z;
}
