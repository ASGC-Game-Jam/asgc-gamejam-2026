// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Discoveries/DiscoveryTypes.h"
#include "InspectPartComponent.generated.h"

class UAtlantisInspectPartComponent;
class UDiscoverySubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnAtlantisInspectPartEvent,
	UAtlantisInspectPartComponent*, Part
);

UCLASS(ClassGroup=(Atlantis), meta=(BlueprintSpawnableComponent, DisplayName="Atlantis Inspect Part"))
class PROJECTATLANTIS_API UAtlantisInspectPartComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	//////////////////
	/// Inspection ///
	//////////////////

	/// Enables or disables inspection of this part
	///
	/// @param bEnabled If the part should be enabled
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Inspection")
	void SetPartEnabled(bool bEnabled);

	/// Completes inspection and registers associated knowledge
	///
	/// @return True if the inspection newly completed successfully
	bool CompleteInspection();

	///////////////
	/// Queries ///
	///////////////

	/// Checks the enabled state of this part
	///
	/// @return True if the part is enabled
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool IsPartEnabled() const { return bPartEnabled; }

	/// Checks if inspection of this part is complete
	///
	/// @return True if the inspection has been completed
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool IsInspectionComplete() const;

	/// Checks if this part can receive inspection focus
	///
	/// @return True if the part is enabled and inspection is incomplete
	UFUNCTION(BlueprintPure, Category = "Atlantis|Inspection")
	bool CanBeFocused() const { return bPartEnabled && !IsInspectionComplete(); }

	//////////////
	/// Events ///
	//////////////

	/// Broadcast when inspection of this part completes
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Inspection")
	FOnAtlantisInspectPartEvent OnInspectionCompleted;

	/// Broadcast when the enabled state changes or inspection completes
	UPROPERTY(BlueprintAssignable, Category = "Atlantis|Inspection")
	FOnAtlantisInspectPartEvent OnFocusableChanged;

protected:
	/////////////////////
	/// Configuration ///
	/////////////////////

	/// If the part starts enabled
	UPROPERTY(EditAnywhere, Category = "Atlantis|Inspection", meta = (DisplayName = "Enabled"))
	bool bPartEnabled = true;

	/// Knowledge acquired by inspecting this part
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection")
	FDiscoveryReference DiscoveryReference;

	/// Stable identifier for this inspection source
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Inspection")
	FName DiscoverySourceId = NAME_None;

private:
	///////////////
	/// Queries ///
	///////////////

	/// Checks if this part has any Discovery acquisition configuration
	///
	/// @return True if any acquisition configuration is assigned
	bool HasDiscoveryConfiguration() const;

	/// Retrieves the Discovery subsystem for the current game instance
	///
	/// @return Discovery subsystem or nullptr if unavailable
	UDiscoverySubsystem* GetDiscoverySubsystem() const;

	/////////////////////
	/// Runtime State ///
	/////////////////////

	/// Temporary completion state for unconfigured inspection parts
	bool bInspectionComplete = false;
};