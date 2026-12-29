// Copyright (c) 2026 ASGC

#include "Interaction/AtlantisInteractorComponent.h"
#include "Interaction/AtlantisInteractableComponent.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Volume.h"
#include "InputAction.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisInteractor, Log, All);

namespace InteractorTraceSettings
{

	constexpr bool bTraceComplex = false;

	constexpr bool bDebugPersistentLines = false;
	constexpr float DebugLifeTime = 0.f;
	constexpr uint8 DebugDepthPriority = 0;
	constexpr float DebugThickness = 1.f;

	// Hit marker: the sweep sphere where it stopped, so the hit is visible even when looking down the line
	constexpr int32 DebugHitSphereSegments = 12;
	// Marker size when TraceRadius is 0 (line trace), so it doesn't collapse to nothing
	constexpr float DebugMinHitSphereRadius = 5.f;
	// Drawn on top of everything: the camera aims through the character, which would otherwise hide the hit
	constexpr uint8 DebugHitDepthPriority = SDPG_Foreground;

	// Volumes and triggers skipped per sweep before giving up, so overlapping ones can't loop forever
	constexpr int32 MaxSkippedHits = 4;
}

namespace
{
	bool HasInteractable(const AActor* Actor)
	{
		return Actor && Actor->FindComponentByClass<UAtlantisInteractableComponent>() != nullptr;
	}

	/** True for trigger-like shapes (query only, no physics) on actors that can't be interacted with,
	 *  e.g. a door's open-trigger box. Walls and other solid geometry have physics collision and still block. */
	bool IsTriggerHit(const FHitResult& Hit)
	{
		const UPrimitiveComponent* Component = Hit.GetComponent();
		return Component
			&& Component->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
			&& !HasInteractable(Hit.GetActor());
	}
}

UAtlantisInteractorComponent::UAtlantisInteractorComponent()
{
	// Ticks to keep the focus trace up to date.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UAtlantisInteractorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!InteractAction)
	{
		UE_LOG(LogAtlantisInteractor, Warning, TEXT("%s on %s: InteractAction is not set, so the interact button does nothing."),
			*GetName(), *GetNameSafe(GetOwner()));
	}
	if (InteractionRange <= 0.f)
	{
		UE_LOG(LogAtlantisInteractor, Warning, TEXT("%s on %s: InteractionRange is 0, so nothing can be focused."),
			*GetName(), *GetNameSafe(GetOwner()));
	}
}

void UAtlantisInteractorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TryBindInput();
	RefreshFocus();
}

void UAtlantisInteractorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LookedAtInteractable.Reset();
	SetFocus(nullptr);
	Super::EndPlay(EndPlayReason);
}

bool UAtlantisInteractorComponent::Interact()
{
	RefreshFocus();
	UAtlantisInteractableComponent* Target = FocusedInteractable.Get();
	return Target && Target->TryInteract(GetOwner());
}

void UAtlantisInteractorComponent::RefreshFocus()
{
	float Distance = 0.f;
	UAtlantisInteractableComponent* Found = FindInteractable(Distance);
	LookedAtInteractable = Found;

	// Only what is in reach can be focused and used

	SetFocus(Distance <= InteractionRange ? Found : nullptr);
}

UAtlantisInteractableComponent* UAtlantisInteractorComponent::FindInteractable(float& OutDistance) const
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	GetViewPoint(ViewLocation, ViewRotation);
	const FVector Direction = ViewRotation.Vector();
	
	const float OwnerDistanceAlongView = FMath::Max(0.f, FVector::DotProduct(Owner->GetActorLocation() - ViewLocation, Direction));
	const FVector Start = ViewLocation + Direction * OwnerDistanceAlongView;
	const FVector End = Start + Direction * FMath::Max(InteractionRange, LookRange);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(AtlantisInteractorTrace), InteractorTraceSettings::bTraceComplex, Owner);
	FHitResult Hit;
	bool bHit = false;

	// Skip volumes (e.g. water) and trigger shapes so they don't hide interactables behind or inside them
	for (int32 Skipped = 0; Skipped <= InteractorTraceSettings::MaxSkippedHits; ++Skipped)
	{
		bHit = World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, TraceChannel,
			FCollisionShape::MakeSphere(TraceRadius), Params);
		if (!bHit)
		{
			break;
		}
		if (AVolume* HitVolume = Cast<AVolume>(Hit.GetActor()))
		{
			Params.AddIgnoredActor(HitVolume);
		}
		else if (IsTriggerHit(Hit))
		{
			// Ignore only the trigger, so the rest of its actor (e.g. the door mesh) still blocks
			Params.AddIgnoredComponent(Hit.GetComponent());
		}
		else
		{
			break;
		}
		bHit = false;
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		DrawDebugLine(World, Start, bHit ? Hit.Location : End, bHit ? FColor::Green : FColor::Red,
			InteractorTraceSettings::bDebugPersistentLines, InteractorTraceSettings::DebugLifeTime,
			InteractorTraceSettings::DebugDepthPriority, InteractorTraceSettings::DebugThickness);
		if (bHit)
		{
			DrawDebugSphere(World, Hit.Location, FMath::Max(TraceRadius, InteractorTraceSettings::DebugMinHitSphereRadius),
				InteractorTraceSettings::DebugHitSphereSegments, FColor::Green,
				InteractorTraceSettings::bDebugPersistentLines, InteractorTraceSettings::DebugLifeTime,
				InteractorTraceSettings::DebugHitDepthPriority, InteractorTraceSettings::DebugThickness);
		}
	}
#endif

	if (!bHit || !Hit.GetActor())
	{
		return nullptr;
	}
	OutDistance = Hit.Distance;

	TArray<UAtlantisInteractableComponent*> Interactables;
	Hit.GetActor()->GetComponents<UAtlantisInteractableComponent>(Interactables);
	for (UAtlantisInteractableComponent* Interactable : Interactables)
	{
		if (Interactable->CanInteract())
		{
			return Interactable;
		}
	}
	return nullptr;
}

void UAtlantisInteractorComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (const AController* Controller = Pawn ? Pawn->GetController() : nullptr)
	{
		Controller->GetPlayerViewPoint(OutLocation, OutRotation);
		return;
	}
	GetOwner()->GetActorEyesViewPoint(OutLocation, OutRotation);
}

void UAtlantisInteractorComponent::SetFocus(UAtlantisInteractableComponent* NewFocus)
{
	AActor* Owner = GetOwner();

	UAtlantisInteractableComponent* NewShown = (NewFocus && ShouldShowFocus()) ? NewFocus : nullptr;
	UAtlantisInteractableComponent* OldShown = ShownFocus.Get();
	
	if (OldShown && OldShown != NewShown)
	{
		OldShown->NotifyUnfocused(Owner);
	}
	ShownFocus = NewShown;
	
	if (NewShown && !NewShown->IsFocusedBy(Owner))
	{
		NewShown->NotifyFocused(Owner);
	}

	UAtlantisInteractableComponent* OldFocus = FocusedInteractable.Get();
	if (NewFocus != OldFocus)
	{
		FocusedInteractable = NewFocus;
		OnFocusChanged.Broadcast(NewFocus, OldFocus);
	}
}

bool UAtlantisInteractorComponent::ShouldShowFocus() const
{
	// Highlight is local visual feedback, so ask "is a local human's PlayerController driving this?".
	// (APawn::IsPlayerControlled checks for a non-bot PlayerState instead, which isn't what we mean.)
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	return Controller && Controller->IsLocalPlayerController();
}

void UAtlantisInteractorComponent::TryBindInput()
{
	const AActor* Owner = GetOwner();
	UInputComponent* Input = Owner ? Owner->InputComponent.Get() : nullptr;
	if (!InteractAction || !Input || Input == BoundInputComponent.Get())
	{
		return;
	}

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(Input))
	{
		EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &UAtlantisInteractorComponent::HandleInteractInput);
		BoundInputComponent = Input;
	}
}
