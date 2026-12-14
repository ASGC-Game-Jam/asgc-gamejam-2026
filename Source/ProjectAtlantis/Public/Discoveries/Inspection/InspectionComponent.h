// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InspectionComponent.generated.h"

class UAtlantisInspectableComponent;
class UAtlantisInspectorComponent;
class UAtlantisInspectPartComponent;
class UAtlantisInspectPartFocusComponent;
class UEnhancedInputComponent;
class UInputAction;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisPartInspectionCompleted, UAtlantisInspectPartComponent*, Part);

UCLASS(Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Atlantis Inspection"))
class PROJECTATLANTIS_API UAtlantisInspectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAtlantisInspectionComponent();

	/// Input action held to inspect the focused part
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection|Input")
	TObjectPtr<UInputAction> UnderstandAction;

	/// Time required to complete inspection of the focused part
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection|Close-up",
		meta = (ClampMin = "0", Units = "Seconds"))
	float HoldDuration = 0.f;

	/// How long it takes to go back to where the player had it
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection|Close-up",
		meta = (ClampMin = "0", Units = "Seconds"))
	float EaseOutDuration = 0.f;

	/// Zoom scale reached when inspection completes
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection|Close-up",
		meta = (ClampMin = "0.01", ClampMax = "1"))
	float InspectionZoomScale = 1.f;

	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	float GetInspectionProgress() const;

	/// True from the press until the object is back where the player had it
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool IsInspectingPart() const { return Phase != EPhase::Idle; }

	/// Broadcast when the focused part completes inspection
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Inspection")
	FOnAtlantisPartInspectionCompleted OnPartInspectionCompleted;

	/// Only ticks while easing in or out
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EPhase : uint8
	{
		Idle,
		EasingIn,
		EasingOut
	};

	UFUNCTION()
	void HandleInspectStarted(UAtlantisInspectableComponent* Inspectable);

	UFUNCTION()
	void HandleInspectEnded(UAtlantisInspectableComponent* Inspectable);

	void HandleUnderstandStarted();
	void HandleUnderstandReleased();

	/// Our own input component on top of the Inspector's. Doesn't block, so the Inspector's input still works
	void PushInspectionInput();
	void PopInspectionInput();

	/// Places the object between the player's pose and the part's close-up, by EaseAlpha
	void ApplyEasedPose() const;

	void CompleteFocusedInspection();

	/// Hands the object back to the player and goes idle
	void Finish();

	EPhase Phase = EPhase::Idle;

	/// 0 = the player's pose, 1 = the part's close-up. Eased (smoothstep) when applied
	float EaseAlpha = 0.f;

	/// Seconds held, real time (the world is frozen while inspecting)
	float HoldTime = 0.f;

	/// The part being inspected
	TWeakObjectPtr<UAtlantisInspectPartComponent> Part;

	/// Where the player had the object when they pressed, and the close-up on the part
	FQuat FromRotation = FQuat::Identity;
	float FromZoomScale = 1.f;
	FQuat ToRotation = FQuat::Identity;
	float ToZoomScale = 1.f;

	TWeakObjectPtr<UAtlantisInspectorComponent> BoundInspector;
	TWeakObjectPtr<UAtlantisInspectPartFocusComponent> PartFocus;

	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> InspectionInputComponent;

	TWeakObjectPtr<APlayerController> InputPlayerController;
};
