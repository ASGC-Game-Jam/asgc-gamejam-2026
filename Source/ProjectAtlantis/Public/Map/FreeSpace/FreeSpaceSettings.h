// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "FreeSpaceSettings.generated.h"

class AActor;
class UPrimitiveComponent;

/// How the free-space grid is built: cube size, what counts as solid and how far the player can reach
USTRUCT(BlueprintType)
struct PROJECTATLANTIS_API FFreeSpaceSettings
{
	GENERATED_BODY()

	// Grid

	/// Edge length of one grid cube. Smaller cubes show smaller passages but cost more probes
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Grid", meta = (ClampMin = "1", Units = "cm"))
	float CubeSize = 0.f;

	/// Extra cubes kept around the level bounds before the fill stops
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Grid", meta = (ClampMin = "0"))
	int32 SafetyMarginCubes = 0;

	/// The fill stops after classifying this many cubes, even if it isn't finished
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Grid", meta = (ClampMin = "1"))
	int32 MaxCells = 0;

	/// Time the fill may spend per frame while it builds in the background
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Grid", meta = (ClampMin = "0.01", Units = "ms"))
	float FrameBudgetMs = 0.f;

	// Reach

	/// Air this far above ground or a water surface is reachable, and the fill spreads through it
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Reach", meta = (ClampMin = "0", Units = "cm"))
	float ClimbHeight = 0.f;

	/// Air this far above ground or a water surface is shown on the map, so walls show up to this height.
	/// Air higher than this is out of reach and never gets a roof
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Reach", meta = (ClampMin = "0", Units = "cm"))
	float ShownAirHeight = 0.f;

	// Solids

	/// Component types that count as solid, for example Static Mesh Component and Brush Component
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Solids")
	TArray<TSubclassOf<UPrimitiveComponent>> SolidComponentClasses;

	/// Actors the fill passes through, for example doors and gates
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Solids")
	TArray<TSubclassOf<AActor>> PassThroughActorClasses;

	/// Actors with this tag are passed through too. Optional, nobody has to tag anything
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Solids")
	FName PassThroughActorTag;

	// Debug

	/// Radius around the player the free-space debug view draws (Atlantis.Map.DrawFreeSpace)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Space|Debug", meta = (ClampMin = "0", Units = "cm"))
	float DebugDrawRadius = 0.f;

	// Queries

	/// True if every value the fill needs is set
	bool IsValid() const
	{
		return CubeSize > 0.f && MaxCells > 0 && FrameBudgetMs > 0.f && !SolidComponentClasses.IsEmpty();
	}

	/// True if the component is one of the solid component types
	bool IsSolidClass(const UPrimitiveComponent& Component) const;

	/// True if the fill passes through the actor, by class or by tag
	bool IsPassThrough(const AActor& Actor) const;
};
