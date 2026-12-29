// Copyright (c) 2026 ASGC

#include "Interaction/InteractPromptComponent.h"
#include "Interaction/AtlantisInteractableComponent.h"
#include "Interaction/AtlantisInteractorComponent.h"
#include "Interaction/InteractPromptWidget.h"
#include "CollisionQueryParams.h"
#include "Discoveries/Inspection/InspectorComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogInteractPrompt, Log, All);

// Lifecycle

UInteractPromptComponent::UInteractPromptComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Keeps ticking while paused so the prompt can hide behind menus
	PrimaryComponentTick.bTickEvenWhenPaused = true;

	// Constant size on screen, and never in the way of the player or the interact sweep
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SetGenerateOverlapEvents(false);
	SetVisibility(false);
}

void UInteractPromptComponent::SetInteractable(UAtlantisInteractableComponent* InInteractable)
{
	Interactable = InInteractable;
}

void UInteractPromptComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!Cast<UInteractPromptWidget>(GetUserWidgetObject()))
	{
		UE_LOG(LogInteractPrompt, Warning,
			TEXT("%s on %s: Widget Class is not an Interact Prompt Widget, so no prompt will show."),
			*GetName(), *GetNameSafe(GetOwner()));
	}
}

void UInteractPromptComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Hide right away when there is nobody to show the prompt to, the game is paused, or an object is being inspected
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UAtlantisInteractorComponent* Interactor = Player
		? Player->FindComponentByClass<UAtlantisInteractorComponent>()
		: nullptr;
	const UAtlantisInspectorComponent* Inspector = Player
		? Player->FindComponentByClass<UAtlantisInspectorComponent>()
		: nullptr;
	const bool bInspecting = Inspector && Inspector->IsInspecting();
	if (!Interactor || !Interactable.IsValid() || GetWorld()->IsPaused() || bInspecting)
	{
		SetShown(false);
		return;
	}

	// Decide what the prompt should look like
	const float Distance = FVector::Dist(Player->GetActorLocation(), GetComponentLocation());
	const bool bLookedAt = Interactor->GetLookedAtInteractable() == Interactable;
	const bool bShouldShow = ShouldShow(*Player, Distance, bLookedAt);
	const float TargetOpen = bShouldShow ? CalculateTargetOpen(*Interactor, Distance, bLookedAt) : 0.f;

	// Move toward it, and hide only once the prompt has closed
	if (bShouldShow)
	{
		SetShown(true);
	}
	SetOpen(OpenTime > 0.f ? FMath::FInterpConstantTo(CurrentOpen, TargetOpen, DeltaTime, 1.f / OpenTime) : TargetOpen);
	if (!bShouldShow && CurrentOpen <= 0.f)
	{
		SetShown(false);
	}
}

// Queries

bool UInteractPromptComponent::ShouldShow(const APawn& Player,float Distance, bool bLookedAt) const
{
	if (!Interactable->CanInteract() || Distance > Interactable->MarkerDistance)
	{
		return false;
	}

	// The look check already stops at walls, so only the nearby marker needs its own sight check

	return bLookedAt || (Interactable->bShowNearbyMarker && !IsSightBlocked(Player));
}

bool UInteractPromptComponent::IsSightBlocked(const APawn& Player) const
{
	const APlayerController* Controller = Cast<APlayerController>(Player.GetController());
	if (!Controller)
	{
		return true;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractPromptSight), false, &Player);
	Params.AddIgnoredActor(GetOwner());
	return GetWorld()->LineTraceTestByChannel(ViewLocation, GetComponentLocation(), SightChannel, Params);
}

float UInteractPromptComponent::CalculateTargetOpen(const UAtlantisInteractorComponent& Interactor,float Distance,bool bLookedAt) const
{
	if (!bLookedAt || !Interactable->CanPromptOpen())
	{
		return 0.f;
	}
	if (Interactor.GetFocusedInteractable() == Interactable)
	{
		return 1.f;
	}

	// Open a little more with each step between the marker distance and the player's reach

	return FMath::GetMappedRangeValueClamped(
		FVector2f(Interactable->MarkerDistance, Interactor.InteractionRange),
		FVector2f(0.f, MaxOpenOutOfReach),
		Distance);
}

// Presentation

void UInteractPromptComponent::SetShown(bool bNewShown)
{
	if (IsVisible() == bNewShown)
	{
		return;
	}
	SetVisibility(bNewShown);

	// Always start from the small marker, with the text the object has now

	CurrentOpen = 0.f;
	UInteractPromptWidget* Prompt = Cast<UInteractPromptWidget>(GetUserWidgetObject());
	if (bNewShown && Prompt)
	{
		Prompt->OnOpenChanged(CurrentOpen);
		Prompt->OnPromptTextChanged(Interactable->PromptText);
	}
}

void UInteractPromptComponent::SetOpen(float NewOpen)
{
	if (CurrentOpen == NewOpen)
	{
		return;
	}
	CurrentOpen = NewOpen;

	if (UInteractPromptWidget* Prompt = Cast<UInteractPromptWidget>(GetUserWidgetObject()))
	{
		Prompt->OnOpenChanged(CurrentOpen);
	}
}
