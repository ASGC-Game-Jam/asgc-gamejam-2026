// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "Map/MapReveal.h"
#include "MapComponent.generated.h"

class ADynamicMeshActor;
class FFreeSpaceGrid;

/// The player's holographic map
UCLASS(Abstract, Blueprintable, ClassGroup = (Atlantis), meta = (DisplayName = "Map"))
class PROJECTATLANTIS_API UMapComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Lifecycle

	UMapComponent();

	// Authored Data

	/// How the free-space grid behind the map is built
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Free Space")
	FFreeSpaceSettings FreeSpaceSettings;

	/// How far from where the player has been the map reveals open space, measured along a path
	/// through open space, never through walls
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Reveal", meta = (ClampMin = "0", Units = "cm"))
	float RevealDistance = 0.f;

	/// How often the map checks whether the player moved and reveals around them
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Reveal", meta = (ClampMin = "0.01", Units = "s"))
	float RevealInterval = 0.f;

	// Reveal

	/// Reveals the space around the player now, if they moved or the grid grew since the last reveal
	void UpdateReveal();

	/// What the map has revealed so far
	const FMapReveal& GetReveal() const { return Reveal; }

	// Surface

	/// Rebuilds the map's surface from what is revealed, if the grid or the reveal changed since the last build
	///
	/// @return True if the surface was rebuilt
	bool UpdateSurface();

	/// The map's surface from the last UpdateSurface, in world space
	const UE::Geometry::FDynamicMesh3& GetSurface() const { return Surface; }

protected:
	// Lifecycle

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Reveal

	/// Timer tick: reveals around the player and draws the debug views
	void HandleRevealTimer();

	// Queries

	/// The free-space grid of this level, null until a build started
	const FFreeSpaceGrid* FindGrid() const;

	// Runtime State

	/// What the map has revealed so far
	FMapReveal Reveal;

	/// Drives the reveal while the player travels
	FTimerHandle RevealTimer;

	/// Player cube of the last reveal
	FIntVector LastRevealCell = FIntVector::ZeroValue;

	/// Grid version of the last reveal
	uint32 LastRevealGridVersion = 0;

	/// A reveal ran at least once
	bool bHasRevealed = false;

	/// The map's surface around what is revealed
	UE::Geometry::FDynamicMesh3 Surface;

	/// Grid version of the last surface build
	uint32 SurfaceGridVersion = 0;

	/// Reveal version of the last surface build
	uint32 SurfaceRevealVersion = 0;

	/// A surface build ran at least once
	bool bHasSurface = false;

	/// Shows the surface in the game view while Atlantis.Map.DrawSurface is on
	UPROPERTY(Transient)
	TObjectPtr<ADynamicMeshActor> SurfaceDebugActor;
};
