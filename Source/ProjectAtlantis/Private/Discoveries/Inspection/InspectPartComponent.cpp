// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectPartComponent.h"
#include "Discoveries/DiscoverySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

//////////////////
/// Inspection ///
//////////////////

void UAtlantisInspectPartComponent::SetPartEnabled(bool bEnabled)
{
	if (bPartEnabled == bEnabled) return;

	bPartEnabled = bEnabled;
	OnFocusableChanged.Broadcast(this);
}

bool UAtlantisInspectPartComponent::CompleteInspection()
{
	// Prevent disabled or previously completed inspections
	if (!CanBeFocused()) return false;

	// Preserve component identity across acquisition events
	const TWeakObjectPtr<UAtlantisInspectPartComponent> InspectedPart(this);

	if (HasDiscoveryConfiguration())
	{
		UDiscoverySubsystem* DiscoverySubsystem = GetDiscoverySubsystem();

		if (!DiscoverySubsystem) return false;

		// Register knowledge and preserve the inspection source
		const EDiscoveryOutcome Outcome =
			DiscoverySubsystem->AcquireDiscoveryFromReference(
				DiscoveryReference,
				EDiscoverySourceType::Inspection,
				DiscoverySourceId,
				{}
			);

		// Invalid acquisitions must not complete the inspection
		if (Outcome == EDiscoveryOutcome::Failed) return false;
	}
	else
	{
		// Preserve prototype behavior for unconfigured parts
		bInspectionComplete = true;
	}

	// Acquisition events may invalidate the component
	if (!InspectedPart.IsValid()) return true;

	OnInspectionCompleted.Broadcast(this);

	// Completion listeners may also invalidate the component
	if (InspectedPart.IsValid())
	{
		OnFocusableChanged.Broadcast(this);
	}

	return true;
}

///////////////
/// Queries ///
///////////////

bool UAtlantisInspectPartComponent::IsInspectionComplete() const
{
	// Preserve prototype behavior for unconfigured parts
	if (!HasDiscoveryConfiguration()) return bInspectionComplete;

	const UDiscoverySubsystem* DiscoverySubsystem = GetDiscoverySubsystem();

	if (!DiscoverySubsystem) return false;

	// Determine completion from this specific acquisition source
	return DiscoverySubsystem->HasAcquiredFromSource(
		DiscoveryReference,
		EDiscoverySourceType::Inspection,
		DiscoverySourceId
	);
}

bool UAtlantisInspectPartComponent::HasDiscoveryConfiguration() const
{
	// Partially configured sources must still undergo acquisition validation
	return DiscoveryReference.Discovery.DataTable != nullptr ||
		!DiscoveryReference.Discovery.RowName.IsNone() ||
		!DiscoveryReference.InformationIds.IsEmpty() ||
		!DiscoverySourceId.IsNone();
}

UDiscoverySubsystem* UAtlantisInspectPartComponent::GetDiscoverySubsystem() const
{
	const UWorld* World = GetWorld();

	if (!World) return nullptr;

	UGameInstance* GameInstance = World->GetGameInstance();

	if (!GameInstance) return nullptr;

	return GameInstance->GetSubsystem<UDiscoverySubsystem>();
}