// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Debug/FreeSpaceDebug.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Map/FreeSpace/Fill/FreeSpaceFill.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/Fill/FreeSpaceLog.h"
#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"

namespace FreeSpaceDebug
{
	/// Debug boxes are drawn at this fraction of a cube so neighbours stay apart
	constexpr float BoxScale = 0.45f;

	/// Value of Atlantis.Map.DrawFreeSpace that hides the grid
	constexpr int32 ModeOff = 0;

	/// Value of Atlantis.Map.DrawFreeSpace that draws every cube state
	constexpr int32 ModeAll = 2;

	/// 0 off, 1 free cubes, 2 free cubes plus walls, out-of-reach air, space outside the level and cubes waiting for streaming
	TAutoConsoleVariable<int32> CVarDrawFreeSpace(
		TEXT("Atlantis.Map.DrawFreeSpace"),
		ModeOff,
		TEXT("Draws the map's free-space grid around the player. 0 off, 1 free cubes (blue water, green air), 2 also walls (grey), out-of-reach air (orange), space outside the level (magenta) and cubes waiting for streaming (red)"),
		ECVF_Cheat);

	/// Debug colour of a cube state
	FColor StateColour(EFreeSpaceCell State)
	{
		switch (State)
		{
		case EFreeSpaceCell::FreeWater: return FColor::Blue;
		case EFreeSpaceCell::FreeAir: return FColor::Green;
		case EFreeSpaceCell::Wall: return FColor::Silver;
		case EFreeSpaceCell::OutOfReach: return FColor::Orange;
		case EFreeSpaceCell::Outside: return FColor::Magenta;
		default: return FColor::Red;
		}
	}

	/// Debug colour of a cube, false when the debug mode doesn't draw its state
	///
	/// @param State State of the cube
	/// @param Mode Value of Atlantis.Map.DrawFreeSpace
	/// @param OutColour Colour to draw the cube in
	/// @return True if the cube is drawn
	bool CubeColour(
		EFreeSpaceCell State,
		int32 Mode,
		FColor& OutColour)
	{
		OutColour = StateColour(State);
		return Mode >= ModeAll || FFreeSpaceGrid::IsFreeState(State);
	}
}

// Debug

void FFreeSpaceDebug::Toggle()
{
	const bool bIsOn = FreeSpaceDebug::CVarDrawFreeSpace.GetValueOnGameThread() > FreeSpaceDebug::ModeOff;
	FreeSpaceDebug::CVarDrawFreeSpace->Set(bIsOn ? FreeSpaceDebug::ModeOff : FreeSpaceDebug::ModeAll, ECVF_SetByConsole);
}

void FFreeSpaceDebug::Draw(
	const UWorld& World,
	const FFreeSpaceGrid& Grid,
	const FFreeSpaceFill& Fill,
	float Radius)
{
#if ENABLE_DRAW_DEBUG
	const int32 Mode = FreeSpaceDebug::CVarDrawFreeSpace.GetValueOnGameThread();
	if (Mode <= FreeSpaceDebug::ModeOff)
	{
		return;
	}

	const APlayerController* Player = World.GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}

	// Safety box

	const FVector Half(Grid.GetCubeSize() * 0.5f);
	const FBox SafetyBox(Grid.CellToWorld(Fill.GetSafetyMin()) - Half, Grid.CellToWorld(Fill.GetSafetyMax()) + Half);
	DrawDebugBox(&World, SafetyBox.GetCenter(), SafetyBox.GetExtent(), FColor::White);

	// Classified cubes within the radius of the player

	const FVector Centre = Pawn->GetActorLocation();
	const float RadiusSquared = FMath::Square(Radius);
	const FVector BoxExtent(Grid.GetCubeSize() * FreeSpaceDebug::BoxScale);

	Grid.ForEachCell([&](const FIntVector& Cell, EFreeSpaceCell State)
	{
		const FVector Location = Grid.CellToWorld(Cell);
		FColor Colour;
		if (FVector::DistSquared(Location, Centre) > RadiusSquared || !FreeSpaceDebug::CubeColour(State, Mode, Colour))
		{
			return;
		}

		DrawDebugBox(&World, Location, BoxExtent, Colour);
	});
#endif
}

void FFreeSpaceDebug::LogStats(
	const FFreeSpaceGrid& Grid,
	const FFreeSpaceProbe& Probe,
	const FFreeSpaceFill& Fill)
{
	// Count every state once

	int32 Counts[static_cast<int32>(EFreeSpaceCell::NotLoaded) + 1] = {};
	Grid.ForEachCell([&Counts](const FIntVector&, EFreeSpaceCell State)
	{
		++Counts[static_cast<int32>(State)];
	});

	const int32 ProbeCount = Probe.GetProbeCount();
	UE_LOG(LogFreeSpace, Log,
		TEXT("Free space built: %d cubes (water %d, air %d, wall %d, out of reach %d, outside %d, not loaded %d) | %d probes, %.1f us/probe | fill %.1f ms over %d steps | safety box hits %d | waiting %d"),
		Grid.GetClassifiedCount(),
		Counts[static_cast<int32>(EFreeSpaceCell::FreeWater)],
		Counts[static_cast<int32>(EFreeSpaceCell::FreeAir)],
		Counts[static_cast<int32>(EFreeSpaceCell::Wall)],
		Counts[static_cast<int32>(EFreeSpaceCell::OutOfReach)],
		Counts[static_cast<int32>(EFreeSpaceCell::Outside)],
		Counts[static_cast<int32>(EFreeSpaceCell::NotLoaded)],
		ProbeCount,
		ProbeCount > 0 ? Probe.GetProbeSeconds() * 1e6 / ProbeCount : 0.0,
		Fill.GetFillSeconds() * 1e3,
		Fill.GetFillSteps(),
		Fill.GetSafetyBoxHits(),
		Fill.GetWaitingCount());
}
