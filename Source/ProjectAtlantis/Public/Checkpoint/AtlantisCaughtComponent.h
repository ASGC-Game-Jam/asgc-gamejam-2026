// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AI/AtlantisAITypes.h"
#include "AtlantisCaughtComponent.generated.h"

class UAtlantisDetectionComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAtlantisCaughtEvent);

/**
 * Soft-fail when an enemy spots the player: instead of combat, the screen fades out, the player respawns at the
 * active AAtlantisCheckpoint (or at their level start if none is active), enemies forget them, and the screen
 * fades back in. Triggers when any enemy's detection reaches Combat with this player as its suspect.
 *
 * Add it to the player controller through a Blueprint child, which holds the tuning (fade times, colour, options).
 * Untick Caught Response Enabled to let enemies enter combat instead.
 */
UCLASS(Blueprintable, ClassGroup = (Atlantis))
class PROJECTATLANTIS_API UAtlantisCaughtComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAtlantisCaughtComponent();

	/** Runs the caught sequence now (debug or scripted catches). Ignored while one is already running. */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Caught")
	void TriggerCaught();

	UFUNCTION(BlueprintPure, Category = "Atlantis|Caught")
	bool IsCaughtSequenceRunning() const { return bSequenceRunning; }

	/** Fired when the player is caught, as the fade out starts. */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Caught")
	FOnAtlantisCaughtEvent OnCaught;

	/** Fired once the player is back in control at the checkpoint. */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Caught")
	FOnAtlantisCaughtEvent OnRespawned;

	/** Off: being spotted is ignored here and enemies go into combat as usual. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|Caught")
	bool bCaughtResponseEnabled = true;

	/** Seconds to fade to FadeColor once caught. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Fade", meta = (ClampMin = 0, UIMin = 0, ForceUnits = "s"))
	float FadeOutDuration = 0.f;

	/** Seconds the screen stays fully faded after the respawn, before fading back in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Fade", meta = (ClampMin = 0, UIMin = 0, ForceUnits = "s"))
	float FadedHoldDuration = 0.f;

	/** Seconds to fade back in at the checkpoint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Fade", meta = (ClampMin = 0, UIMin = 0, ForceUnits = "s"))
	float FadeInDuration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Fade")
	FLinearColor FadeColor = FLinearColor::Black;

	/** Fade the game audio along with the picture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Fade")
	bool bFadeAudio = false;

	/** On respawn, enemies also return to where they spawned (they always forget the player). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Respawn")
	bool bReturnEnemiesHome = false;

	/** On respawn, the player's oxygen is refilled to capacity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Caught|Respawn")
	bool bRefillOxygen = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleAnyStatusChanged(UAtlantisDetectionComponent* Detection, EMonsterStatus OldStatus, EMonsterStatus NewStatus);

	/** Screen fully faded: move the player, reset them and the enemies, then hold. */
	void HandleFadedOut();
	/** Hold over: fade back in. */
	void HandleHoldFinished();
	/** Faded in: give control back. */
	void HandleFadedIn();

	void RespawnPlayer();

	/** Calls Callback after Delay seconds, or right away when Delay is 0 (a 0 s timer would never fire). */
	void RunAfter(float Delay, void (UAtlantisCaughtComponent::*Callback)());

	APlayerController* GetPlayerController() const;

	FTimerHandle SequenceTimer;
	bool bSequenceRunning = false;
	/** Whether controls were enabled when caught, so we only re-enable what we disabled. */
	bool bControlsWereEnabled = false;
};
