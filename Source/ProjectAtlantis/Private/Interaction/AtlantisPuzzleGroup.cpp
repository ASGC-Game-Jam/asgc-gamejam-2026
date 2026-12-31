// Copyright (c) 2026 ASGC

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
		
		if (AAtlantisPuzzleGroup* Group = Cast<AAtlantisPuzzleGroup>(Member))
		{
			ValidMembers.Add(Member);
			Group->OnGroupCompleted.AddDynamic(this,&AAtlantisPuzzleGroup::HandleMemberGroupCompleted);
			continue;
		}
		
		TInlineComponentArray<UAtlantisInteractableComponent*> Interactables;
		Member->GetComponents<UAtlantisInteractableComponent>(Interactables);
		if (Interactables.IsEmpty())
		{
			UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: member %s has no Atlantis Interactable component, it is skipped."),
				*GetName(), *Member->GetName());
			continue;
		}

		ValidMembers.Add(Member);
		for (UAtlantisInteractableComponent* Interactable : Interactables)
		{
			const FDelegateHandle Handle = Interactable->OnInteractedNative.AddUObject(this, &AAtlantisPuzzleGroup::HandleMemberInteracted);
			Bindings.Emplace(Interactable, Handle);
		}
	}

	if (!Members.IsEmpty() && ValidMembers.IsEmpty())
	{
		UE_LOG(LogAtlantisPuzzleGroup, Warning, TEXT("%s: no usable members, so it can never be completed."), *GetName());
	}

	RefreshPrompts();
}

void AAtlantisPuzzleGroup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		if (UAtlantisInteractableComponent* Interactable = Binding.Key.Get())
		{
			Interactable->OnInteractedNative.Remove(Binding.Value);
			Interactable->SetPromptCanOpen(true);
		}
		if ()
	}
	Bindings.Reset();
	Super::EndPlay(EndPlayReason);
}

void AAtlantisPuzzleGroup::ResetPuzzle()
{
	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		UAtlantisInteractableComponent* Interactable = Binding.Key.Get();
		if (Interactable && (Interactable->bSingleUse || CompletedMembers.Contains(Interactable->GetOwner())))
		{
			Interactable->SetInteractionEnabled(true);
		}
	}

	CompletedMembers.Reset();
	bIsComplete = false;
	RefreshPrompts();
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

	// A member that counted is done, and the next one may open its prompt

	DisableMember(Member);
	RefreshPrompts();

	Interactable->OnPuzzleStepCompleted.Broadcast(Interactor);
	OnStepCompleted.Broadcast(this, Member, CompletedMembers.Num());

	// Re-check bIsComplete: a step completed handler may have used another member and completed the group already
	if (!bIsComplete && CompletedMembers.Num() == ValidMembers.Num())
	{
		bIsComplete = true;
		OnGroupCompleted.Broadcast(this);
	}
}

void AAtlantisPuzzleGroup::HandleMemberGroupCompleted(AAtlantisPuzzleGroup* Group)
{
	UE_LOG(LogAtlantisPuzzleGroup,Log,TEXT("%s: member group %s is complete."), *GetName(), *Group->GetName());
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

void AAtlantisPuzzleGroup::DisableMember(const AActor* Member)
{
	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		UAtlantisInteractableComponent* Interactable = Binding.Key.Get();
		if (Interactable && Interactable->GetOwner() == Member)
		{
			Interactable->SetInteractionEnabled(false);
		}
	}
}

void AAtlantisPuzzleGroup::RefreshPrompts()
{
	for (const TPair<TWeakObjectPtr<UAtlantisInteractableComponent>, FDelegateHandle>& Binding : Bindings)
	{
		if (UAtlantisInteractableComponent* Interactable = Binding.Key.Get())
		{
			Interactable->SetPromptCanOpen(CanComplete(Interactable->GetOwner()));
		}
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
