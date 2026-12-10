// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectDiscoveryComponent.h"
#include "Discoveries/Inspection/InspectableComponent.h"
#include "Discoveries/Inspection/InspectorComponent.h"
#include "Discoveries/Inspection/InspectPartComponent.h"
#include "Discoveries/Inspection/InspectPartFocusComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisInspectDiscovery, Log, All);

UAtlantisInspectDiscoveryComponent::UAtlantisInspectDiscoveryComponent()
{
	// Only switched on while easing
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UAtlantisInspectDiscoveryComponent::BeginPlay()
{
	Super::BeginPlay();

	UAtlantisInspectorComponent* Inspector = GetOwner()->FindComponentByClass<UAtlantisInspectorComponent>();
	UAtlantisInspectPartFocusComponent* Focus = GetOwner()->FindComponentByClass<UAtlantisInspectPartFocusComponent>();
	if (!Inspector || !Focus)
	{
		UE_LOG(LogAtlantisInspectDiscovery, Warning,
			TEXT("%s on %s: needs an Atlantis Inspector and an Atlantis Inspect Part Focus on this actor, so nothing can be discovered."),
			*GetName(), *GetNameSafe(GetOwner()));
		return;
	}

	Inspector->OnInspectStarted.AddDynamic(this, &UAtlantisInspectDiscoveryComponent::HandleInspectStarted);
	Inspector->OnInspectEnded.AddDynamic(this, &UAtlantisInspectDiscoveryComponent::HandleInspectEnded);
	BoundInspector = Inspector;
	PartFocus = Focus;
}

void UAtlantisInspectDiscoveryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAtlantisInspectorComponent* Inspector = BoundInspector.Get())
	{
		Inspector->OnInspectStarted.RemoveDynamic(this, &UAtlantisInspectDiscoveryComponent::HandleInspectStarted);
		Inspector->OnInspectEnded.RemoveDynamic(this, &UAtlantisInspectDiscoveryComponent::HandleInspectEnded);
	}
	HandleInspectEnded(nullptr);
	BoundInspector.Reset();
	PartFocus.Reset();

	Super::EndPlay(EndPlayReason);
}

void UAtlantisInspectDiscoveryComponent::HandleInspectStarted(UAtlantisInspectableComponent* Inspectable)
{
	if (!UnderstandAction)
	{
		UE_LOG(LogAtlantisInspectDiscovery, Warning, TEXT("%s on %s: UnderstandAction not set, parts can't be discovered."),
			*GetName(), *GetNameSafe(GetOwner()));
		return;
	}
	PushDiscoveryInput();
}

void UAtlantisInspectDiscoveryComponent::HandleInspectEnded(UAtlantisInspectableComponent* Inspectable)
{
	// No easing back: the Inspector is putting the object away anyway
	Finish();
	PopDiscoveryInput();
}

void UAtlantisInspectDiscoveryComponent::PushDiscoveryInput()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PlayerController = Pawn ? Pawn->GetController<APlayerController>() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	DiscoveryInputComponent = NewObject<UEnhancedInputComponent>(PlayerController, UEnhancedInputComponent::StaticClass(), NAME_None, RF_Transient);
	DiscoveryInputComponent->BindAction(UnderstandAction, ETriggerEvent::Started, this, &UAtlantisInspectDiscoveryComponent::HandleUnderstandStarted);
	DiscoveryInputComponent->BindAction(UnderstandAction, ETriggerEvent::Completed, this, &UAtlantisInspectDiscoveryComponent::HandleUnderstandReleased);
	DiscoveryInputComponent->BindAction(UnderstandAction, ETriggerEvent::Canceled, this, &UAtlantisInspectDiscoveryComponent::HandleUnderstandReleased);
	PlayerController->PushInputComponent(DiscoveryInputComponent);
	InputPlayerController = PlayerController;
}

void UAtlantisInspectDiscoveryComponent::PopDiscoveryInput()
{
	if (APlayerController* PlayerController = InputPlayerController.Get())
	{
		if (DiscoveryInputComponent)
		{
			PlayerController->PopInputComponent(DiscoveryInputComponent);
		}
	}
	DiscoveryInputComponent = nullptr;
	InputPlayerController.Reset();
}

void UAtlantisInspectDiscoveryComponent::HandleUnderstandStarted()
{
	UAtlantisInspectorComponent* Inspector = BoundInspector.Get();
	const UAtlantisInspectPartFocusComponent* Focus = PartFocus.Get();
	UAtlantisInspectPartComponent* Focused = Focus ? Focus->GetFocusedPart() : nullptr;
	if (Phase != EPhase::Idle || !Inspector || !Focused)
	{
		return;
	}

	if (HoldDuration <= 0.f || EaseOutDuration <= 0.f)
	{
		UE_LOG(LogAtlantisInspectDiscovery, Warning, TEXT("%s on %s: HoldDuration or EaseOutDuration not set, can't discover."),
			*GetName(), *GetNameSafe(GetOwner()));
		return;
	}

	FromRotation = Inspector->GetPlayerObjectRotation();
	FromZoomScale = Inspector->GetPlayerZoomScale();

	// Close-up: the smallest turn that points the part straight at the camera, then zoom in
	const FVector Center = Inspector->GetInspectedObjectCenter();
	const FVector ToPart = (Focused->GetComponentLocation() - Center).GetSafeNormal();
	const FVector ToCamera = (Inspector->GetInspectView().GetLocation() - Center).GetSafeNormal();
	ToRotation = FQuat::FindBetweenNormals(ToPart, ToCamera) * FromRotation;
	ToZoomScale = FMath::Max(DiscoveryZoomScale, Inspector->MinZoomScale);

	Part = Focused;
	Phase = EPhase::EasingIn;
	HoldTime = 0.f;
	EaseAlpha = 0.f;
	SetComponentTickEnabled(true);
}

void UAtlantisInspectDiscoveryComponent::HandleUnderstandReleased()
{
	if (Phase == EPhase::EasingIn)
	{
		Phase = EPhase::EasingOut;
	}
}

void UAtlantisInspectDiscoveryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// DeltaTime is slowed down by the frozen world, so use real time
	const float RealDeltaTime = GetWorld()->DeltaRealTimeSeconds;

	if (Phase == EPhase::EasingIn)
	{
		// The close-up follows the hold, so it lands exactly when the part is discovered
		HoldTime += RealDeltaTime;
		EaseAlpha = FMath::Min(HoldTime / HoldDuration, 1.f);
		ApplyEasedPose();
		if (HoldTime >= HoldDuration)
		{
			Discover();
		}
	}
	else if (Phase == EPhase::EasingOut)
	{
		EaseAlpha = FMath::Max(EaseAlpha - RealDeltaTime / EaseOutDuration, 0.f);
		ApplyEasedPose();
		if (EaseAlpha <= 0.f)
		{
			Finish();
		}
	}
}

void UAtlantisInspectDiscoveryComponent::ApplyEasedPose() const
{
	if (UAtlantisInspectorComponent* Inspector = BoundInspector.Get())
	{
		const float Alpha = GetDiscoveryProgress();
		Inspector->SetPoseOverride(FQuat::Slerp(FromRotation, ToRotation, Alpha), FMath::Lerp(FromZoomScale, ToZoomScale, Alpha));
	}
}

void UAtlantisInspectDiscoveryComponent::Discover()
{
	Phase = EPhase::EasingOut;
	UAtlantisInspectPartComponent* Discovered = Part.Get();
	if (!Discovered)
	{
		return;
	}

	UE_LOG(LogAtlantisInspectDiscovery, Log, TEXT("Discovered part: %s on %s"),
		*GetNameSafe(Discovered), *GetNameSafe(Discovered->GetOwner()));
	Discovered->MarkDiscovered();
	OnPartDiscovered.Broadcast(Discovered);
}

void UAtlantisInspectDiscoveryComponent::Finish()
{
	if (Phase == EPhase::Idle)
	{
		return;
	}

	Phase = EPhase::Idle;
	EaseAlpha = 0.f;
	HoldTime = 0.f;
	Part.Reset();
	SetComponentTickEnabled(false);
	if (UAtlantisInspectorComponent* Inspector = BoundInspector.Get())
	{
		Inspector->ClearPoseOverride();
	}
}

float UAtlantisInspectDiscoveryComponent::GetDiscoveryProgress() const
{
	return FMath::SmoothStep(0.f, 1.f, EaseAlpha);
}
