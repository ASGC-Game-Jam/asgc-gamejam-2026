// Copyright (c) 2026 ASGC

#include "Map/Debug/MapRevealDebug.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/MapReveal.h"

namespace MapRevealDebug
{
	/// Debug boxes are drawn at this fraction of a cube so neighbours stay apart
	constexpr float BoxScale = 0.4f;

	/// 0 off, 1 revealed free cubes, 2 revealed walls too
	TAutoConsoleVariable<int32> CVarDrawReveal(
		TEXT("Atlantis.Map.DrawReveal"),
		0,
		TEXT("Draws what the map has revealed around the player. 0 off, 1 revealed free cubes (cyan water, yellow air), 2 also revealed walls (white)"),
		ECVF_Cheat);
}

// Debug

void FMapRevealDebug::Draw(
	const UWorld& World,
	const FFreeSpaceGrid& Grid,
	const FMapReveal& Reveal,
	const FVector& Centre,
	float Radius,
	float LifeTime)
{
#if ENABLE_DRAW_DEBUG
	const int32 Mode = MapRevealDebug::CVarDrawReveal.GetValueOnGameThread();
	if (Mode <= 0)
	{
		return;
	}

	const FVector BoxExtent(Grid.GetCubeSize() * MapRevealDebug::BoxScale);
	const float RadiusSquared = FMath::Square(Radius);

	Reveal.ForEachRevealed([&](const FIntVector& Cell)
	{
		const FVector Location = Grid.CellToWorld(Cell);
		if (FVector::DistSquared(Location, Centre) > RadiusSquared)
		{
			return;
		}

		// Colour by what the grid says the cube is

		const EFreeSpaceCell State = Grid.GetCell(Cell);
		FColor Colour;
		if (State == EFreeSpaceCell::FreeWater)
		{
			Colour = FColor::Cyan;
		}
		else if (State == EFreeSpaceCell::FreeAir)
		{
			Colour = FColor::Yellow;
		}
		else if (Mode >= 2)
		{
			Colour = FColor::White;
		}
		else
		{
			return;
		}

		DrawDebugBox(&World, Location, BoxExtent, Colour, false, LifeTime);
	});
#endif
}
