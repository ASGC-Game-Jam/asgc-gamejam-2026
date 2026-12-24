// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "MapComponent.generated.h"

class APawn;
class UInputAction;
class UInputComponent;
class UInputMappingContext;

/// The player's holographic map
///
/// Lives on the player. Starts building the free-space grid the map is drawn from as soon as
/// the player enters the level. All tuning is set in a Blueprint child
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

	/// Opens and closes the map
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Controls")
	TObjectPtr<UInputAction> MapAction;

	/// Maps the key of Map Action, active while the player controls the pawn
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Controls")
	TObjectPtr<UInputMappingContext> MapMappingContext;

	// Map

	/// Opens the map, or closes it if it is open. Until the map screen exists, shows the free-space cubes
	void ToggleMap();

protected:
	// Lifecycle

	virtual void BeginPlay() override;

private:
	// Input

	/// The pawn got a controller: its input is ready to bind
	///
	/// @param Pawn Pawn that was possessed
	UFUNCTION()
	void HandlePawnRestarted(APawn* Pawn);

	/// Binds Map Action once per input component and adds its mapping context
	///
	/// @param Pawn Pawn the map is on
	void BindInput(const APawn& Pawn);

	// Runtime State

	/// Input component Map Action is bound on
	TWeakObjectPtr<UInputComponent> BoundInputComponent;
};
