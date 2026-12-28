// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Fill/FreeSpaceRules.h"

#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"
#include "Map/FreeSpace/Sensing/FreeSpaceStreaming.h"
#include "Map/FreeSpace/Sensing/FreeSpaceWater.h"

namespace FreeSpaceRules
{
	/// True if the rules haven't settled what the cube is: never classified, or waiting for streaming
	bool IsUnclassified(EFreeSpaceCell State)
	{
		return State == EFreeSpaceCell::Unknown || State == EFreeSpaceCell::NotLoaded;
	}
}

// Lifecycle

void FFreeSpaceRules::Start(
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
	SafetyBottomZ = Grid->CellToWorld(SafetyMin).Z - Grid->GetCubeSize() * 0.5f;
}

// Rules

EFreeSpaceVisit FFreeSpaceRules::Classify(
	const FIntVector& Cell,
	const FIntVector& Offset)
{
	// Classified cubes are final, only waiting ones get another look

	if (!FreeSpaceRules::IsUnclassified(Grid->GetCell(Cell)))
	{
		return EFreeSpaceVisit::Done;
	}

	// Stop rule 1: never leave the level

	if (!IsInsideSafetyBox(Cell))
	{
		return EFreeSpaceVisit::SafetyBoxHit;
	}

	// Space that hasn't streamed in waits; the fill tries again when something loads

	if (!Streaming->IsLoaded(*Grid, Cell))
	{
		return WaitForStreaming(Cell);
	}

	if (Probe->IsBlocked(*Grid, Cell))
	{
		Grid->SetCell(Cell, EFreeSpaceCell::Wall);
		return EFreeSpaceVisit::Done;
	}

	return ClassifyEmpty(Cell, Offset);
}

EFreeSpaceSeed FFreeSpaceRules::ClassifySeed(const FIntVector& Cell)
{
	const EFreeSpaceCell State = Grid->GetCell(Cell);
	if (FFreeSpaceGrid::IsFreeState(State))
	{
		return EFreeSpaceSeed::AlreadyFree;
	}

	if (State == EFreeSpaceCell::Wall || !IsInsideSafetyBox(Cell))
	{
		return EFreeSpaceSeed::Unusable;
	}

	if (!Streaming->IsLoaded(*Grid, Cell))
	{
		return EFreeSpaceSeed::NotLoaded;
	}

	if (Probe->IsBlocked(*Grid, Cell))
	{
		return EFreeSpaceSeed::Unusable;
	}

	return Water->IsInWater(Grid->CellToWorld(Cell)) ? EFreeSpaceSeed::Water : EFreeSpaceSeed::Air;
}

EFreeSpaceVisit FFreeSpaceRules::ClassifyEmpty(
	const FIntVector& Cell,
	const FIntVector& Offset)
{
	const FVector Centre = Grid->CellToWorld(Cell);

	// Empty space with nothing below it is open space around the level, never part of it.
	// A floor that hasn't streamed in yet can't be seen, so the cube waits for it

	if (!Probe->HasFloorBelow(Centre, SafetyBottomZ))
	{
		if (!Streaming->IsColumnLoaded(*Grid, Cell, SafetyMin.Z))
		{
			return WaitForStreaming(Cell);
		}

		Grid->SetCell(Cell, EFreeSpaceCell::Outside);
		return EFreeSpaceVisit::Done;
	}

	// Stop rule 2: water is reachable everywhere

	if (Water->IsInWater(Centre))
	{
		Grid->SetCell(Cell, EFreeSpaceCell::FreeWater);
		return EFreeSpaceVisit::SpreadAll;
	}

	return ClassifyAir(Cell, Offset);
}

EFreeSpaceVisit FFreeSpaceRules::ClassifyAir(
	const FIntVector& Cell,
	const FIntVector& Offset)
{
	// Stop rule 3: air counts only close above ground or a water surface

	float SupportHeight = 0.f;
	if (!MeasureSupportHeight(Cell, SupportHeight))
	{
		return WaitForStreaming(Cell);
	}

	const bool bReachable = SupportHeight <= Settings.ClimbHeight;
	const bool bShown = bReachable || SupportHeight <= Settings.ShownAirHeight;
	Grid->SetCell(Cell, bShown ? EFreeSpaceCell::FreeAir : EFreeSpaceCell::OutOfReach);

	if (bReachable)
	{
		return EFreeSpaceVisit::SpreadAll;
	}

	// Walking off a ledge or falling: keep dropping until something holds the player

	return Offset.Z <= 0 ? EFreeSpaceVisit::SpreadDown : EFreeSpaceVisit::Done;
}

EFreeSpaceVisit FFreeSpaceRules::WaitForStreaming(const FIntVector& Cell)
{
	Grid->SetCell(Cell, EFreeSpaceCell::NotLoaded);
	return EFreeSpaceVisit::Wait;
}

bool FFreeSpaceRules::MeasureSupportHeight(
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
		const bool bUnclassified = FreeSpaceRules::IsUnclassified(Known);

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

bool FFreeSpaceRules::IsInsideSafetyBox(const FIntVector& Cell) const
{
	return Cell.X >= SafetyMin.X && Cell.Y >= SafetyMin.Y && Cell.Z >= SafetyMin.Z
		&& Cell.X <= SafetyMax.X && Cell.Y <= SafetyMax.Y && Cell.Z <= SafetyMax.Z;
}
