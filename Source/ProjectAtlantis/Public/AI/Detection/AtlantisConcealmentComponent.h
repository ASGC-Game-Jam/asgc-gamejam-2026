// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "AtlantisConcealmentComponent.generated.h"

/**
 * A walk-in volume that hides the player from enemy sight (tall grass, thick kelp, ...). Add it to a Blueprint actor
 * next to its visuals and size the box to cover them.
 *
 * While the player overlaps it (and is crouched, if bRequiresCrouch), UAtlantisDetectionComponent treats them as
 * concealed: the meter stops filling and they can't be (re)discovered, exactly like a hiding spot.
 */
UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class PROJECTATLANTIS_API UAtlantisConcealmentComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	/** True if this volume hides Target right now (Target must already overlap it). */
	UFUNCTION(BlueprintPure, Category = "Atlantis|AI|Detection")
	bool Conceals(const AActor* Target) const;

	/** Only hides characters that are crouched. Off = hides anyone inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|AI|Detection")
	bool bRequiresCrouch = true;
};
