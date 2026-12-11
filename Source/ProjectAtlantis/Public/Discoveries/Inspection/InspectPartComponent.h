// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Discoveries/DiscoveryTypes.h"
#include "InspectPartComponent.generated.h"

class UAtlantisInspectPartComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisInspectPartEvent, UAtlantisInspectPartComponent*, Part);

UCLASS(ClassGroup=(Atlantis), meta=(BlueprintSpawnableComponent, DisplayName="Atlantis Inspect Part"))
class PROJECTATLANTIS_API UAtlantisInspectPartComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool IsPartEnabled() const { return bPartEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Atlantis|Inspection")
	void SetPartEnabled(bool bEnabled);

	/// Whether inspection of this part is complete
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool IsInspectionComplete() const;

	/// Whether the part is enabled and its inspection is incomplete
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool CanBeFocused() const { return bPartEnabled && !IsInspectionComplete(); }

	/// Called when the player completes inspection of the part
	void CompleteInspection();

	/// Broadcast when inspection of this part completes
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Inspection")
	FOnAtlantisInspectPartEvent OnInspectionCompleted;

	/// Broadcast when the enabled state changes or inspection completes
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Inspection")
	FOnAtlantisInspectPartEvent OnFocusableChanged;

protected:
	/// Whether the part starts focusable. Can be changed at runtime with SetPartEnabled
	UPROPERTY(EditAnywhere, Category = "Atlantis|Inspection", meta = (DisplayName = "Enabled"))
	bool bPartEnabled = true;

	/// Knowledge acquired by inspecting this part
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection")
	FDiscoveryReference DiscoveryReference;

	/// Stable identifier for this inspection source
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection")
	FName DiscoverySourceId = NAME_None;

private:
	/// Local completion state used by unconfigured parts
	bool bInspectionComplete = false;
};
