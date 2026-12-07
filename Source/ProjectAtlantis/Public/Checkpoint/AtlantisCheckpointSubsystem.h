// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AtlantisCheckpointSubsystem.generated.h"

class AAtlantisCheckpoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisCheckpointActivated, AAtlantisCheckpoint*, Checkpoint);

/** Tracks the active AAtlantisCheckpoint in the world: the place the player respawns after being caught. */
UCLASS()
class PROJECTATLANTIS_API UAtlantisCheckpointSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Makes Checkpoint active if none is yet, or if its Order is higher than the active one's. Returns whether it did. */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Checkpoint")
	bool TryActivate(AAtlantisCheckpoint* Checkpoint);

	UFUNCTION(BlueprintPure, Category = "Atlantis|Checkpoint")
	AAtlantisCheckpoint* GetActiveCheckpoint() const { return ActiveCheckpoint.Get(); }

	/** The active checkpoint's spawn transform. False when no checkpoint has been activated. */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Checkpoint")
	bool GetRespawnTransform(FTransform& OutTransform) const;

	/** Fired when a checkpoint becomes active (hook for UI or sound). */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Checkpoint")
	FOnAtlantisCheckpointActivated OnCheckpointActivated;

private:
	TWeakObjectPtr<AAtlantisCheckpoint> ActiveCheckpoint;
};
