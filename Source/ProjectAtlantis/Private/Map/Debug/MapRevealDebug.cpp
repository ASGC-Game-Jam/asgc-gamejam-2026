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

	/// Debug colour of a revealed cube, false when the debug mode doesn't draw its state
	///
	/// @param State What the grid says the cube is
	/// @param Mode Value of Atlantis.Map.DrawReveal
	/// @param OutColour Colour to draw the cube in
	/// @return True if the cube is drawn
	bool CubeColour(
		EFreeSpaceCell State,
		int32 Mode,
		FColor& OutColour)
	{
		switch (State)
		{
		case EFreeSpaceCell::FreeWater: OutColour = FColor::Cyan; return true;
		case EFreeSpaceCell::FreeAir: OutColour = FColor::Yellow; return true;
		default: OutColour = FColor::White; return Mode >= 2;
		}
	}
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
		// Colour by what the grid says the cube is

		const FVector Location = Grid.CellToWorld(Cell);
		FColor Colour;
		if (FVector::DistSquared(Location, Centre) > RadiusSquared
			|| !MapRevealDebug::CubeColour(Grid.GetCell(Cell), Mode, Colour))
		{
			return;
		}

		DrawDebugBox(&World, Location, BoxExtent, Colour, false, LifeTime);
	});
#endif
}
