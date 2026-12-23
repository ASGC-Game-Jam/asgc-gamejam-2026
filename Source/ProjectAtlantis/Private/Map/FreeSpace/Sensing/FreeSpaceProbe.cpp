// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/Sensing/FreeSpaceProbe.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"

namespace FreeSpaceProbe
{
	/// Shrinks each probe box so geometry that only touches a cube's face doesn't fill it
	constexpr float Inset = 1.f;
}

// Lifecycle

void FFreeSpaceProbe::Reset(
	const UWorld& InWorld,
	const FFreeSpaceSettings& InSettings,
	ECollisionChannel InChannel)
{
	World = &InWorld;
	Settings = InSettings;
	Channel = InChannel;
	Results.Reset();
	ProbeCount = 0;
	ProbeSeconds = 0.0;
}

// Queries

bool FFreeSpaceProbe::IsBlocked(
	const FFreeSpaceGrid& Grid,
	const FIntVector& Cell)
{
	if (const bool* Known = Results.Find(Cell))
	{
		return *Known;
	}

	const UWorld* ProbeWorld = World.Get();
	if (!ProbeWorld)
	{
		return false;
	}

	const double StartTime = FPlatformTime::Seconds();

	// Box the size of the cube on the seeker's channel; characters never count

	FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeSpaceProbe), false);
	FCollisionResponseParams Responses;
	Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	const FVector HalfExtent(Grid.GetCubeSize() * 0.5f - FreeSpaceProbe::Inset);
	TArray<FOverlapResult> Overlaps;
	ProbeWorld->OverlapMultiByChannel(Overlaps, Grid.CellToWorld(Cell), FQuat::Identity, Channel,
		FCollisionShape::MakeBox(HalfExtent), Params, Responses);

	// Only real level geometry counts

	const bool bBlocked = Overlaps.ContainsByPredicate([this](const FOverlapResult& Overlap)
	{
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		return Overlap.bBlockingHit && Component && IsSolid(*Component);
	});

	Results.Add(Cell, bBlocked);
	++ProbeCount;
	ProbeSeconds += FPlatformTime::Seconds() - StartTime;
	return bBlocked;
}

bool FFreeSpaceProbe::HasFloorBelow(
	const FVector& Start,
	double BottomZ) const
{
	const UWorld* ProbeWorld = World.Get();
	if (!ProbeWorld)
	{
		return true;
	}

	const FVector End(Start.X, Start.Y, BottomZ);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeSpaceFloor), false);
	FCollisionResponseParams Responses;
	Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	// Blockers that aren't level geometry are skipped and the trace runs again past them

	FHitResult Hit;
	while (ProbeWorld->LineTraceSingleByChannel(Hit, Start, End, Channel, Params, Responses))
	{
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (!Component || IsSolid(*Component))
		{
			return true;
		}
		Params.AddIgnoredComponent(Component);
	}

	return false;
}

bool FFreeSpaceProbe::IsSolid(const UPrimitiveComponent& Component) const
{
	const AActor* Owner = Component.GetOwner();
	return Settings.IsSolidClass(Component) && !(Owner && Settings.IsPassThrough(*Owner));
}
