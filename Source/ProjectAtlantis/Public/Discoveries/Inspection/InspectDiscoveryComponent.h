// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InspectDiscoveryComponent.generated.h"

class UAtlantisInspectableComponent;
class UAtlantisInspectorComponent;
class UAtlantisInspectPartComponent;
class UAtlantisInspectPartFocusComponent;
class UEnhancedInputComponent;
class UInputAction;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisPartDiscovered, UAtlantisInspectPartComponent*, Part);

UCLASS(Blueprintable, ClassGroup=(Atlantis), meta=(DisplayName="Atlantis Inspect Discovery"))
class PROJECTATLANTIS_API UAtlantisInspectDiscoveryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAtlantisInspectDiscoveryComponent();

	/** Held to discover the focused part */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Input")
	TObjectPtr<UInputAction> UnderstandAction;

	/** How long the player has to hold to discover the part */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Discovery",
		meta = (ClampMin = "0", Units = "Seconds"))
	float HoldDuration = 0.f;

	/** How long it takes to go back to where the player had it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Discovery",
		meta = (ClampMin = "0", Units = "Seconds"))
	float EaseOutDuration = 0.f;

	/** How close the object comes while discovering */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Discoveries|Inspection|Discovery",
		meta = (ClampMin = "0.01", ClampMax = "1"))
	float DiscoveryZoomScale = 1.f;
	
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	float GetDiscoveryProgress() const;

	/** True from the press until the object is back where the player had it */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool IsDiscovering() const { return Phase != EPhase::Idle; }

	/** The player held long enough on Part */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisPartDiscovered OnPartDiscovered;

	/** Only ticks while easing in or out */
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

	/** Our own input component on top of the Inspector's. Doesn't block, so the Inspector's input still works */
	void PushDiscoveryInput();
	void PopDiscoveryInput();

	/** Places the object between the player's pose and the part's close-up, by EaseAlpha */
	void ApplyEasedPose() const;

	void Discover();

	/** Hands the object back to the player and goes idle */
	void Finish();

	EPhase Phase = EPhase::Idle;

	/** 0 = the player's pose, 1 = the part's close-up. Eased (smoothstep) when applied */
	float EaseAlpha = 0.f;

	/** Seconds held, real time (the world is frozen while inspecting) */
	float HoldTime = 0.f;

	/** The part being discovered */
	TWeakObjectPtr<UAtlantisInspectPartComponent> Part;

	/** Where the player had the object when they pressed, and the close-up on the part */
	FQuat FromRotation = FQuat::Identity;
	float FromZoomScale = 1.f;
	FQuat ToRotation = FQuat::Identity;
	float ToZoomScale = 1.f;

	TWeakObjectPtr<UAtlantisInspectorComponent> BoundInspector;
	TWeakObjectPtr<UAtlantisInspectPartFocusComponent> PartFocus;

	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> DiscoveryInputComponent;

	TWeakObjectPtr<APlayerController> InputPlayerController;
};
