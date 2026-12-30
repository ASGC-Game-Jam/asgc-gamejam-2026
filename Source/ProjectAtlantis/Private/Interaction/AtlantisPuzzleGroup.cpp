#include "Interaction/AtlantisPuzzleGroup.h"
#include "Interaction/AtlantisInteractableComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisPuzzleGroup, Log, All);

AAtlantisPuzzleGroup::AAtlantisPuzzleGroup()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	// So the group can be seen and clicked in the level (uses the engine's default actor icon)
	if (UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite")))
	{
		Sprite->SetupAttachment(RootComponent);
	}
#endif
}

void AAtlantisPuzzleGroup::BeginPlay()
{
	Super::BeginPlay();

	if (Members.IsEmpty())
	{
		UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: Members is empty, so it can never be completed."), *GetName());
	}

	ValidMembers.Reset();
	TSet<const AActor*> Seen;
	for (AActor* Member : Members)
	{
		if (!Member)
		{
			UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: Members has an empty slot, it is skipped."), *GetName());
			continue;
		}
		bool bAlreadySeen = false;
		Seen.Add(Member, &bAlreadySeen);
		if (bAlreadySeen)
		{
			UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: %s is in Members twice, the second entry is skipped."),
			       *GetName(), *Member->GetName());
			continue;
		}

		TInlineComponentArray<UAtlantisInteractableComponent*> Interactables;
		Member->GetComponents<UAtlantisInteractableComponent>(Interactables);
		if (Interactables.IsEmpty())
		{
			UE_LOG(LogAtlantisPuzzleGroup, Warning,
			       TEXT("%s: member %s has no Atlantis Interactable component, it is skipped."),
			       *GetName(), *Member->GetName());
			continue;
		}

		ValidMembers.Add(Member);
		for (UAtlantisInteractableComponent* Interactable : Interactables)
		{
			const FDelegateHandle Handle = Interactable->OnInteractedNative.AddUObject(
				this, &AAtlantisPuzzleGroup::HandleMemberInteracted);
			Bindings.Emplace(Interactable, Handle);
		}
	}

	if (!Members.IsEmpty() && ValidMembers.IsEmpty())
	{
		UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: no usable members, so it can never be completed."),
		       *GetName());
	}
}

void AAtlantisPuzzleGroup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		if (UAtlantisInteractableComponent* Interactable = Binding.Key.Get())
		{
			Interactable->OnInteractedNative.Remove(Binding.Value);
		}
	}
	Bindings.Reset();
	Super::EndPlay(EndPlayReason);
}

void AAtlantisPuzzleGroup::ResetPuzzle()
{
	CompletedMembers.Reset();
	bIsComplete = false;

	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		if (UAtlantisInteractableComponent* Interactable = Binding.Key.Get(); Interactable && Interactable->bSingleUse)
		{
			Interactable->SetInteractionEnabled(true);
		}
	}
}

void AAtlantisPuzzleGroup::HandleMemberInteracted(UAtlantisInteractableComponent* Interactable, AActor* Interactor)
{
	AActor* Member = Interactable ? Interactable->GetOwner() : nullptr;
	if (bIsComplete || !IsPlayerInteractor(Interactor) || !CanComplete(Member))
	{
		// Members that already counted stay spent; any other ignored use is given back
		if (!CompletedMembers.Contains(Member))
		{
			RefundUse(Interactable);
		}
		return;
	}

	CompletedMembers.Add(Member);
	OnStepCompleted.Broadcast(this, Member, CompletedMembers.Num());

	// Re-check bIsComplete: an OnStepCompleted handler may have used another member and completed the group already
	if (!bIsComplete && CompletedMembers.Num() == ValidMembers.Num())
	{
		bIsComplete = true;
		OnGroupCompleted.Broadcast(this);
	}
}

bool AAtlantisPuzzleGroup::CanComplete(const AActor* Member) const
{
	if (!Member || CompletedMembers.Contains(Member))
	{
		return false;
	}

	switch (Order)
	{
	case EAtlantisPuzzleOrder::InOrder:
		return ValidMembers.IsValidIndex(CompletedMembers.Num()) && ValidMembers[CompletedMembers.Num()] == Member;
	case EAtlantisPuzzleOrder::AnyOrder:
	default:
		return ValidMembers.Contains(Member);
	}
}

bool AAtlantisPuzzleGroup::IsPlayerInteractor(const AActor* Interactor)
{
	const APawn* Pawn = Cast<APawn>(Interactor);
	return Pawn && Pawn->IsPlayerControlled();
}

void AAtlantisPuzzleGroup::RefundUse(UAtlantisInteractableComponent* Interactable)
{
	if (Interactable && Interactable->bSingleUse)
	{
		Interactable->SetInteractionEnabled(true);
	}
}