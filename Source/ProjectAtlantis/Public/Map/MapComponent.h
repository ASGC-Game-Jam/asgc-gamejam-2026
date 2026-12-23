// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "Map/MapReveal.h"
#include "MapComponent.generated.h"

/// The player's holographic map
///
/// Lives on the player. Starts building the free-space grid the map is drawn from as soon as
/// the player enters the level, and keeps revealing the space around the player as they travel,
/// also while the map is closed. All tuning is set in a Blueprint child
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

protected:
	// Lifecycle

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Reveal

	/// Timer tick: reveals around the player and draws the debug view
	void HandleRevealTimer();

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
};
