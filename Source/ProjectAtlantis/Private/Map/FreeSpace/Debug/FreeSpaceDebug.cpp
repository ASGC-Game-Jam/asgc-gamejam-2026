// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Debug/FreeSpaceDebug.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Map/FreeSpace/Fill/FreeSpaceFill.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceLog.h"
#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"

namespace FreeSpaceDebug
{
	/// Debug boxes are drawn at this fraction of a cube so neighbours stay apart
	constexpr float BoxScale = 0.45f;

	/// 0 off, 1 free cubes, 2 free cubes plus walls, out-of-reach air, space outside the level and cubes waiting for streaming
	TAutoConsoleVariable<int32> CVarDrawFreeSpace(
		TEXT("Atlantis.Map.DrawFreeSpace"),
		0,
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
}

// Debug

void FFreeSpaceDebug::Draw(
	const UWorld& World,
	const FFreeSpaceGrid& Grid,
	const FFreeSpaceFill& Fill,
	float Radius)
{
#if ENABLE_DRAW_DEBUG
	const int32 Mode = FreeSpaceDebug::CVarDrawFreeSpace.GetValueOnGameThread();
	const APlayerController* Player = World.GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (Mode <= 0 || !Pawn)
	{
		return;
	}

	// Safety box

	const FVector Half(Grid.GetCubeSize() * 0.5f);
	const FBox SafetyBox(Grid.CellToWorld(Fill.GetSafetyMin()) - Half, Grid.CellToWorld(Fill.GetSafetyMax()) + Half);
	DrawDebugBox(&World, SafetyBox.GetCenter(), SafetyBox.GetExtent(), FColor::White);

	// Cubes around the player, read straight from the grid

	const FIntVector Centre = Grid.WorldToCell(Pawn->GetActorLocation());
	const int32 Reach = FMath::CeilToInt(Radius / Grid.GetCubeSize());
	const FVector BoxExtent(Grid.GetCubeSize() * FreeSpaceDebug::BoxScale);

	for (int32 X = -Reach; X <= Reach; ++X)
	{
		for (int32 Y = -Reach; Y <= Reach; ++Y)
		{
			for (int32 Z = -Reach; Z <= Reach; ++Z)
			{
				const FIntVector Cell = Centre + FIntVector(X, Y, Z);
				const EFreeSpaceCell State = Grid.GetCell(Cell);
				const bool bFree = State == EFreeSpaceCell::FreeWater || State == EFreeSpaceCell::FreeAir;
				if (State == EFreeSpaceCell::Unknown || (!bFree && Mode < 2))
				{
					continue;
				}

				DrawDebugBox(&World, Grid.CellToWorld(Cell), BoxExtent, FreeSpaceDebug::StateColour(State));
			}
		}
	}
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
