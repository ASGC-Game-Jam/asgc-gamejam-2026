// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Map/MapGeometrySource.h"
#include "MapRuntimeScanSource.generated.h"

class AActor;

/// Builds the map from the level as it is when the map opens
///
/// Keeps every visible primitive that blocks the player and is big enough to matter,
/// so designers never author map data. Nothing is cached between openings
UCLASS(BlueprintType, meta = (DisplayName = "Runtime Level Scan"))
class PROJECTATLANTIS_API UAtlantisMapRuntimeScanSource : public UAtlantisMapGeometrySource
{
	GENERATED_BODY()

public:
	// Queries

	/// Scans every actor in the world and keeps the primitives that pass the filter
	///
	/// @param World World the map is opened in
	/// @param Viewer Pawn whose collision channel decides what counts as solid
	/// @param OutPrimitives Primitives to draw, emptied first
	virtual void GatherPrimitives(
		const UWorld& World,
		const APawn& Viewer,
		TArray<UPrimitiveComponent*>& OutPrimitives
	) const override;

	// Authored Data

	/// Component types the map may draw, for example Static Mesh Component
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Filter")
	TArray<TSubclassOf<UPrimitiveComponent>> IncludedComponentClasses;

	/// Smallest size a primitive needs along its longest side to appear on the map
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Filter", meta = (ClampMin = "0", Units = "cm"))
	float MinBoundsSize = 0.f;

	/// Actors with this tag never appear on the map. Optional, nobody has to tag anything
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Filter")
	FName HiddenActorTag;

private:
	// Filter

	/// True if the actor can contribute primitives at all
	///
	/// @param Actor Actor being scanned
	/// @param Viewer Pawn the map is opened for
	/// @return False for the viewer, other pawns, hidden actors and tagged actors
	bool IsActorAllowed(
		const AActor& Actor,
		const APawn& Viewer
	) const;

	/// True if the primitive is solid, visible and large enough to draw
	///
	/// @param Primitive Primitive being scanned
	/// @param ViewerChannel Collision object type of the viewer
	/// @return True if the primitive passes every filter
	bool IsPrimitiveAllowed(
		const UPrimitiveComponent& Primitive,
		ECollisionChannel ViewerChannel
	) const;
};
