// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AtlantisInteractableComponent.generated.h"

class UMaterialInterface;
class UMeshComponent;
class UAtlantisInteractableComponent;
class UInteractPromptComponent;

/** Fired on the interactable when an interactor (the player) uses it */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAtlantisOnInteracted, AActor*, Interactor);

/** C++ version of OnInteracted that also says which interactable fired, so one listener can watch many (e.g. puzzle groups) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FAtlantisOnInteractedNative, UAtlantisInteractableComponent* /*Interactable*/, AActor* /*Interactor*/);

/** Fired when an interactor starts or stops looking at this interactable*/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAtlantisOnInteractableFocusChanged, AActor*, Interactor);


/**
 * Not spawnable directly: designers add a Blueprint child, which holds all configuration
 * (prompt text, highlight material...). Nothing is hard-coded here.
 */
UCLASS(Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Atlantis Interactable"))
class PROJECTATLANTIS_API UAtlantisInteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAtlantisInteractableComponent();

	/** Text a prompt widget can show for this interactable like "Talk" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|Interaction")
	FText PromptText;

	/** If true, the interactable disables itself after its first successful interaction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|Interaction")
	bool bSingleUse = false;

	/** If true, the owner's meshes get HighlightMaterial as overlay while the player is looking at it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|Interaction|Highlight")
	bool bHighlightWhenFocused = true;

	/** Overlay material applied to the owner's meshes while focused */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atlantis|Interaction|Highlight")
	TObjectPtr<UMaterialInterface> HighlightMaterial;

	/// Prompt created on the owner at Begin Play. Empty for no prompt
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Interaction|Prompt")
	TSubclassOf<UInteractPromptComponent> PromptClass;

	/// Distance from the player at which the prompt appears
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Interaction|Prompt", meta = (ClampMin = "0", Units = "Centimeters"))
	float MarkerDistance = 0.f;

	/// Shows the small marker when the player is near but not looking. Turn off for secrets and hidden clues
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Interaction|Prompt")
	bool bShowNearbyMarker = true;

	/// Moves the prompt away from the center of the owner's meshes, in the owner's local space
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Interaction|Prompt")
	FVector PromptOffset = FVector::ZeroVector;

	/** Called when an interactor uses this interactable. Put the object-specific behavior here */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Interaction")
	FAtlantisOnInteracted OnInteracted;

	/// Called when a use of this interactable counts towards its Atlantis Puzzle Group. Put the solved look here, like a mesh swap
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Interaction")
	FAtlantisOnInteracted OnPuzzleStepCompleted;

	/** Fired right after OnInteracted. C++ only */
	FAtlantisOnInteractedNative OnInteractedNative;

	/** Called when an interactor starts looking at this interactable */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Interaction")
	FAtlantisOnInteractableFocusChanged OnFocused;

	/** Called when an interactor stops looking at this interactable */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Interaction")
	FAtlantisOnInteractableFocusChanged OnUnfocused;

	/** Runs the interaction if allowed. Returns true if OnInteracted was broadcast */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Interaction")
	bool TryInteract(AActor* Interactor);

	/** Whether this interactable can currently be used */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Interaction")
	bool CanInteract() const { return bEnabled; }

	/** Turns the interactable on/off */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Interaction")
	void SetInteractionEnabled(bool bNewEnabled);

	/// Sets whether the prompt can open. While it can't, the prompt stays the small marker even when the player looks at it
	///
	/// @param bNewCanOpen True to let the prompt open
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Interaction")
	void SetPromptCanOpen(bool bNewCanOpen) { bPromptCanOpen = bNewCanOpen; }

	/// Whether the prompt can open, or only show the small marker
	UFUNCTION(BlueprintPure, Category = "Atlantis|Interaction")
	bool CanPromptOpen() const { return bPromptCanOpen; }

	/** Whether an interactor is currently looking at this interactable. */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Interaction")
	bool IsFocused() const;

	/** Whether this specific interactor is currently looking at this interactable */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Interaction")
	bool IsFocusedBy(AActor* Interactor) const { return Interactor && FocusingInteractors.Contains(Interactor); }

protected:
	/** The interactor is the only class outside this one (and subclasses) allowed to call the Notify functions */
	friend class UAtlantisInteractorComponent;

	/** Called by UAtlantisInteractorComponent. Not exposed to Blueprints */
	void NotifyFocused(AActor* Interactor);

	/** Called by UAtlantisInteractorComponent. Not exposed to Blueprints */
	void NotifyUnfocused(AActor* Interactor);

	/** Starting enabled state. Use SetInteractionEnabled at runtime */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Interaction", meta = (DisplayName = "Enabled"))
	bool bEnabled = true;

	/** Warns if the Blueprint is missing configuration */
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/// Creates the prompt on the owner, if there is a prompt class
	void CreatePrompt();

	/** Applies or removes HighlightMaterial on the owner's meshes, restoring their previous overlay */
	void SetHighlighted(bool bHighlighted);

	/// False keeps the prompt as the small marker
	bool bPromptCanOpen = true;

	/** Everyone currently looking at this. The highlight stays on until the last one looks away */
	TSet<TWeakObjectPtr<AActor>> FocusingInteractors;

	/** Overlay materials the meshes had before highlighting, so they can be restored */
	TMap<TWeakObjectPtr<UMeshComponent>, TWeakObjectPtr<UMaterialInterface>> SavedOverlayMaterials;
};
