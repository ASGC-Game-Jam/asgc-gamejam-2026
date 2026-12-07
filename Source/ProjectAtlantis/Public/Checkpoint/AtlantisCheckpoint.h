// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AtlantisCheckpoint.generated.h"

class UArrowComponent;
class UBoxComponent;

/**
 * A respawn point the level designer places. The player activates it by walking into its Trigger box; when caught
 * (see UAtlantisCaughtComponent) they reappear at SpawnPoint, facing its arrow.
 *
 * Checkpoints only move forward: one activates only if its Order is higher than the active checkpoint's, so walking
 * back through an earlier one never costs progress. Mark the level's first one Start Active.
 */
UCLASS(Blueprintable)
class PROJECTATLANTIS_API AAtlantisCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	AAtlantisCheckpoint();

	/** Where the player respawns (location and facing). */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Checkpoint")
	FTransform GetSpawnTransform() const;

	UFUNCTION(BlueprintPure, Category = "Atlantis|Checkpoint")
	int32 GetOrder() const { return Order; }

	/** Walking into this box activates the checkpoint. Resize it to fit the area. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atlantis|Checkpoint")
	TObjectPtr<UBoxComponent> Trigger;

	/** The player respawns here, facing the arrow. Move it anywhere; it doesn't have to be inside the trigger. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atlantis|Checkpoint")
	TObjectPtr<UArrowComponent> SpawnPoint;

protected:
	virtual void BeginPlay() override;

	/** Progress order: only a checkpoint with a higher Order than the active one can take over. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Atlantis|Checkpoint")
	int32 Order = 0;

	/** Active from the start of the level (the level's first checkpoint). */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Atlantis|Checkpoint")
	bool bStartActive = false;

private:
	UFUNCTION()
	void HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
