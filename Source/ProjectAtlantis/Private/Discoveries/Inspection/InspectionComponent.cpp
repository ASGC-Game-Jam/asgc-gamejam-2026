// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectionComponent.h"
#include "Discoveries/Inspection/InspectableComponent.h"
#include "Discoveries/Inspection/InspectorComponent.h"
#include "Discoveries/Inspection/InspectPartComponent.h"
#include "Discoveries/Inspection/InspectPartFocusComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisInspection, Log, All);

UAtlantisInspectionComponent::UAtlantisInspectionComponent()
{
	// Only switched on while easing
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UAtlantisInspectionComponent::BeginPlay()
{
	Super::BeginPlay();

	UAtlantisInspectorComponent* Inspector = GetOwner()->FindComponentByClass<UAtlantisInspectorComponent>();
	UAtlantisInspectPartFocusComponent* Focus = GetOwner()->FindComponentByClass<UAtlantisInspectPartFocusComponent>();
	if (!Inspector || !Focus)
	{
		UE_LOG(LogAtlantisInspection, Warning,
			TEXT("%s on %s: needs an Atlantis Inspector and an Atlantis Inspect Part Focus on this actor, which are required for inspection"),
			*GetName(), *GetNameSafe(GetOwner()));
		return;
	}

	Inspector->OnInspectStarted.AddDynamic(this, &UAtlantisInspectionComponent::HandleInspectStarted);
	Inspector->OnInspectEnded.AddDynamic(this, &UAtlantisInspectionComponent::HandleInspectEnded);
	BoundInspector = Inspector;
	PartFocus = Focus;
}

void UAtlantisInspectionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAtlantisInspectorComponent* Inspector = BoundInspector.Get())
	{
		Inspector->OnInspectStarted.RemoveDynamic(this, &UAtlantisInspectionComponent::HandleInspectStarted);
		Inspector->OnInspectEnded.RemoveDynamic(this, &UAtlantisInspectionComponent::HandleInspectEnded);
	}
	HandleInspectEnded(nullptr);
	BoundInspector.Reset();
	PartFocus.Reset();

	Super::EndPlay(EndPlayReason);
}

void UAtlantisInspectionComponent::HandleInspectStarted(UAtlantisInspectableComponent* Inspectable)
{
	if (!UnderstandAction)
	{
		UE_LOG(LogAtlantisInspection, Warning, TEXT("%s on %s: UnderstandAction not set, inspection cannot start"),
			*GetName(), *GetNameSafe(GetOwner()));
		return;
	}
	PushInspectionInput();
}

void UAtlantisInspectionComponent::HandleInspectEnded(UAtlantisInspectableComponent* Inspectable)
{
	// No easing back: the Inspector is putting the object away anyway
	Finish();
	PopInspectionInput();
}

void UAtlantisInspectionComponent::PushInspectionInput()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PlayerController = Pawn ? Pawn->GetController<APlayerController>() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	InspectionInputComponent = NewObject<UEnhancedInputComponent>(PlayerController, UEnhancedInputComponent::StaticClass(), NAME_None, RF_Transient);
	InspectionInputComponent->BindAction(UnderstandAction, ETriggerEvent::Started, this, &UAtlantisInspectionComponent::HandleUnderstandStarted);
	InspectionInputComponent->BindAction(UnderstandAction, ETriggerEvent::Completed, this, &UAtlantisInspectionComponent::HandleUnderstandReleased);
	InspectionInputComponent->BindAction(UnderstandAction, ETriggerEvent::Canceled, this, &UAtlantisInspectionComponent::HandleUnderstandReleased);
	PlayerController->PushInputComponent(InspectionInputComponent);
	InputPlayerController = PlayerController;
}

void UAtlantisInspectionComponent::PopInspectionInput()
{
	if (APlayerController* PlayerController = InputPlayerController.Get())
	{
		if (InspectionInputComponent)
		{
			PlayerController->PopInputComponent(InspectionInputComponent);
		}
	}
	InspectionInputComponent = nullptr;
	InputPlayerController.Reset();
}

void UAtlantisInspectionComponent::HandleUnderstandStarted()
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
		UE_LOG(LogAtlantisInspection, Warning, TEXT("%s on %s: HoldDuration or EaseOutDuration not set, inspection cannot start"),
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
	ToZoomScale = FMath::Max(InspectionZoomScale, Inspector->MinZoomScale);

	Part = Focused;
	Phase = EPhase::EasingIn;
	HoldTime = 0.f;
	EaseAlpha = 0.f;
	SetComponentTickEnabled(true);
}

void UAtlantisInspectionComponent::HandleUnderstandReleased()
{
	if (Phase == EPhase::EasingIn)
	{
		Phase = EPhase::EasingOut;
	}
}

void UAtlantisInspectionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// DeltaTime is slowed down by the frozen world, so use real time
	const float RealDeltaTime = GetWorld()->DeltaRealTimeSeconds;

	if (Phase == EPhase::EasingIn)
	{
		// The close-up follows the hold, so it lands exactly when inspection completes
		HoldTime += RealDeltaTime;
		EaseAlpha = FMath::Min(HoldTime / HoldDuration, 1.f);
		ApplyEasedPose();
		if (HoldTime >= HoldDuration)
		{
			CompleteFocusedInspection();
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

void UAtlantisInspectionComponent::ApplyEasedPose() const
{
	if (UAtlantisInspectorComponent* Inspector = BoundInspector.Get())
	{
		const float Alpha = GetInspectionProgress();
		Inspector->SetPoseOverride(FQuat::Slerp(FromRotation, ToRotation, Alpha), FMath::Lerp(FromZoomScale, ToZoomScale, Alpha));
	}
}

void UAtlantisInspectionComponent::CompleteFocusedInspection()
{
	Phase = EPhase::EasingOut;

	// Preserve the original part in case completion events change the active part
	const TWeakObjectPtr<UAtlantisInspectPartComponent> CompletedPart = Part;

	UAtlantisInspectPartComponent* InspectedPart = CompletedPart.Get();

	// Only continue if the inspection completes successfully
	if (!InspectedPart || !InspectedPart->CompleteInspection()) return;

	// Completion events may invalidate the inspected part
	InspectedPart = CompletedPart.Get();

	if (!InspectedPart) return;

	UE_LOG(
		LogAtlantisInspection,
		Log,
		TEXT("Completed inspection of %s on %s"),
		*GetNameSafe(InspectedPart),
		*GetNameSafe(InspectedPart->GetOwner())
	);

	// Notify listeners after successful completion
	OnPartInspectionCompleted.Broadcast(InspectedPart);

}

void UAtlantisInspectionComponent::Finish()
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

float UAtlantisInspectionComponent::GetInspectionProgress() const
{
	return FMath::SmoothStep(0.f, 1.f, EaseAlpha);
}
