// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "InspectPartComponent.generated.h"

class UAtlantisInspectPartComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtlantisInspectPartEvent, UAtlantisInspectPartComponent*, Part);

UCLASS(ClassGroup=(Atlantis), meta=(BlueprintSpawnableComponent, DisplayName="Atlantis Inspect Part"))
class PROJECTATLANTIS_API UAtlantisInspectPartComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool IsPartEnabled() const { return bPartEnabled; }
	
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Discoveries|Inspection")
	void SetPartEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool IsDiscovered() const { return bDiscovered; }

	/** Enabled and not discovered yet */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool CanBeFocused() const { return bPartEnabled && !bDiscovered; }

	/** Called by the Atlantis Inspect Discovery when the player finishes the discovery*/
	void MarkDiscovered();

	/** The player found this part */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectPartEvent OnDiscovered;

	/** Enabled or discovered changed, so whether it can be focused may have too */
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Discoveries|Inspection")
	FOnAtlantisInspectPartEvent OnFocusableChanged;

protected:
	/** Whether the part starts focusable. Can be changed at runtime with SetPartEnabled */
	UPROPERTY(EditAnywhere, Category = "Atlantis|Discoveries|Inspection", meta = (DisplayName = "Enabled"))
	bool bPartEnabled = true;

private:
	/** TEMP */
	bool bDiscovered = false;
};
