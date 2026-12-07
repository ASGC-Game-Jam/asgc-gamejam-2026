// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MapGeometrySource.generated.h"

class APawn;
class UPrimitiveComponent;
class UWorld;

/// Decides which level geometry the holographic map shows
///
/// Picked and configured inline on the map capture Blueprint. The runtime scan is the only
/// source today; a baked source can be added later without touching the map itself
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class PROJECTATLANTIS_API UAtlantisMapGeometrySource : public UObject
{
	GENERATED_BODY()

public:
	// Queries

	/// Collects the primitives the map should draw
	///
	/// @param World World the map is opened in
	/// @param Viewer Pawn the map is opened for, used to decide what blocks the player
	/// @param OutPrimitives Primitives to draw, emptied first
	virtual void GatherPrimitives(
		const UWorld& World,
		const APawn& Viewer,
		TArray<UPrimitiveComponent*>& OutPrimitives
	) const PURE_VIRTUAL(UAtlantisMapGeometrySource::GatherPrimitives, );
};
