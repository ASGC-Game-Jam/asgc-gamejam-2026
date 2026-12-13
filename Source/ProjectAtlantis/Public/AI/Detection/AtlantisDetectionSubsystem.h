// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AI/AtlantisAITypes.h"
#include "AtlantisDetectionSubsystem.generated.h"

class UAtlantisDetectionComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAnyAtlantisDetectionStatusChanged, UAtlantisDetectionComponent*, Detection,
	EMonsterStatus, OldStatus, EMonsterStatus, NewStatus);

/**
 * Registry of every enemy's UAtlantisDetectionComponent in the world (they register themselves in BeginPlay).
 *
 * Lets world-level systems react to any enemy without iterating actors (e.g. the caught response when any enemy
 * reaches Combat), and resets every enemy at once (e.g. after the player respawns at a checkpoint).
 */
UCLASS()
class PROJECTATLANTIS_API UAtlantisDetectionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void Register(UAtlantisDetectionComponent* Detection);
	void Unregister(UAtlantisDetectionComponent* Detection);

	/** Called by a detection component whenever its status changes; re-broadcast as OnAnyStatusChanged. */
	void NotifyStatusChanged(UAtlantisDetectionComponent* Detection, EMonsterStatus OldStatus, EMonsterStatus NewStatus);

	/**
	 * Every enemy forgets Target (meter, aggro, search, perception). With bReturnHome, every enemy pawn is also
	 * teleported back to where it was when detection first ran, and its movement stopped.
	 */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|AI|Detection")
	void ResetEnemiesFor(AActor* Target, bool bReturnHome);

	/** Fired when any registered enemy's detection status changes. */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|AI|Detection")
	FOnAnyAtlantisDetectionStatusChanged OnAnyStatusChanged;

private:
	TArray<TWeakObjectPtr<UAtlantisDetectionComponent>> Detections;
};
