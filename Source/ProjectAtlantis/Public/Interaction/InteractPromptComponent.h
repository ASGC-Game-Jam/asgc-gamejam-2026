// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "InteractPromptComponent.generated.h"

class APawn;
class UAtlantisInteractableComponent;
class UAtlantisInteractorComponent;

/// Shows the interact prompt on one interactable and opens it as the player gets closer and looks at it
///
/// Created by the interactable at Begin Play. The Blueprint child sets the widget class and the timing
UCLASS(Abstract, Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Interact Prompt"))
class PROJECTATLANTIS_API UInteractPromptComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	// Lifecycle

	UInteractPromptComponent();

	/// Sets the interactable this prompt belongs to
	///
	/// @param InInteractable Interactable to show the prompt for
	void SetInteractable(UAtlantisInteractableComponent* InInteractable);

	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction
	) override;

protected:
	virtual void BeginPlay() override;

	// Authored Data

	/// Seconds the prompt takes to open or close completely. 0 is instant
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atlantis|Interaction", meta = (ClampMin = "0", Units = "Seconds"))
	float OpenTime = 0.f;

	/// How far the prompt can open while the object is still out of reach, so fully open always means it can be used
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atlantis|Interaction", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxOpenOutOfReach = 0.f;

	/// Channel used to check that nothing stands between the camera and the prompt
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atlantis|Interaction")
	TEnumAsByte<ECollisionChannel> SightChannel = ECC_Visibility;

private:
	// Queries

	/// Checks whether the prompt should be on screen
	///
	/// @param Player Pawn of the local player
	/// @param Distance Distance from the player to the prompt
	/// @param bLookedAt True if the player is looking at the interactable
	/// @return True if the prompt should be on screen
	bool ShouldShow(
		const APawn& Player,
		float Distance,
		bool bLookedAt
	) const;

	/// Checks whether something solid stands between the camera and the prompt
	bool IsSightBlocked(const APawn& Player) const;

	/// Calculates how open the prompt should be
	///
	/// @param Interactor Interactor of the local player
	/// @param Distance Distance from the player to the prompt
	/// @param bLookedAt True if the player is looking at the interactable
	/// @return 0 for the small marker, 1 for fully open
	float CalculateTargetOpen(
		const UAtlantisInteractorComponent& Interactor,
		float Distance,
		bool bLookedAt
	) const;

	// Presentation

	/// Shows or hides the prompt, and gives the widget the current text when it appears
	void SetShown(bool bNewShown);

	/// Stores the new value and passes it to the widget
	void SetOpen(float NewOpen);

	// Runtime State

	/// Interactable this prompt belongs to
	TWeakObjectPtr<UAtlantisInteractableComponent> Interactable;

	/// How open the prompt is right now, from 0 to 1
	float CurrentOpen = 0.f;
};
