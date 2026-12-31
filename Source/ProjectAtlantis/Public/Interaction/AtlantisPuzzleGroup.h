// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AtlantisPuzzleGroup.generated.h"

class AAtlantisPuzzleGroup;
class UAtlantisInteractableComponent;

/** How the members of a puzzle group have to be used */
UENUM(BlueprintType)
enum class EAtlantisPuzzleOrder : uint8
{
	/** Every member, in any order */
	AnyOrder UMETA(DisplayName = "Any Order"),
	/** Every member, in the order of the Members list. Using one out of turn doesn't count (Single Use members stay usable) */
	InOrder UMETA(DisplayName = "In Order"),
};

/** Fired each time a member counts towards the group */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAtlantisOnPuzzleStepCompleted,
                                               AAtlantisPuzzleGroup*, Group, AActor*, Member, int32, CompletedCount);

/** Fired when every member has been used (again after Reset Puzzle and solving it again) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAtlantisOnPuzzleGroupCompleted, AAtlantisPuzzleGroup*, Group);

/**
 * A set of interactables and other puzzle groups that must all be done to solve a puzzle.
 * Members can be any actor with an Atlantis Interactable component, or another puzzle group: no special
 * parent class and no wiring inside the member. The group listens to them itself.
 */
UCLASS(Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Atlantis Puzzle Group"))
class PROJECTATLANTIS_API AAtlantisPuzzleGroup : public AActor
{
	GENERATED_BODY()

public:
	AAtlantisPuzzleGroup();

	/** Actors that are part of this puzzle. Each must be another puzzle group, or have an Atlantis Interactable component
	 * when the group's BeginPlay runs. Empty slots, duplicates and any other actor are skipped (with a warning) */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Atlantis|Puzzle")
	TArray<TObjectPtr<AActor>> Members;

	/** Whether members can be used in any order or must follow the Members list */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Puzzle")
	EAtlantisPuzzleOrder Order = EAtlantisPuzzleOrder::AnyOrder;

	/** Fired each time a member counts towards the group (e.g. for progress feedback) */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Puzzle")
	FAtlantisOnPuzzleStepCompleted OnStepCompleted;

	/** Fired when the whole group is solved. Open doors etc. from here */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Puzzle")
	FAtlantisOnPuzzleGroupCompleted OnGroupCompleted;

	UFUNCTION(BlueprintPure, Category = "Atlantis|Puzzle")
	bool IsComplete() const { return bIsComplete; }

	/** How many members have been used so far */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Puzzle")
	int32 GetCompletedCount() const { return CompletedMembers.Num(); }

	/** Clears progress so the puzzle can be solved again. Re-enables the members that were used */
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Puzzle")
	void ResetPuzzle();

protected:
	/** Starts listening to the members' interactables and to the members that are groups */
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleMemberInteracted(UAtlantisInteractableComponent* Interactable, AActor* Interactor);

	/// Called when a member that is itself a puzzle group is solved
	///
	/// @param Group Member group that was solved
	UFUNCTION()
	void HandleMemberGroupCompleted(AAtlantisPuzzleGroup* Group);

	/** Whether Member is the one that may count next */
	bool CanComplete(const AActor* Member) const;

	/// Turns off every interactable of a member that is done
	///
	/// @param Member Member to turn off
	void DisableMember(const AActor* Member);

	/// Lets only the members that may count next open their prompt. The others keep the small marker
	void RefreshPrompts();

	/** Only the player solves puzzles, so AI interactors don't count */
	static bool IsPlayerInteractor(const AActor* Interactor);

	/** Gives a use back to a Single Use interactable whose use didn't count, so it can't lock the puzzle */
	static void RefundUse(UAtlantisInteractableComponent* Interactable);

	/** Members that can actually be done (no empty slots, duplicates or actors that are neither a group nor have an interactable),
	 * in Members order. Filled on BeginPlay; this is what the group needs to complete */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> ValidMembers;

	/** Members used so far, in the order they were used */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> CompletedMembers;

	bool bIsComplete = false;

	/** Interactables this group listens to, to unbind on EndPlay */
	TArray<TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>> Bindings;
};
