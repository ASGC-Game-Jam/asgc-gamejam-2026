// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Map/FreeSpace/FreeSpaceSettings.h"
#include "MapComponent.generated.h"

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

protected:
	// Lifecycle

	virtual void BeginPlay() override;
};
