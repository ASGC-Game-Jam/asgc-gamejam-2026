// Copyright (c) 2026 ASGC

#include "Discoveries/Inspection/InspectPartComponent.h"
#include "Discoveries/DiscoverySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UAtlantisInspectPartComponent::SetPartEnabled(bool bEnabled)
{
	if (bPartEnabled == bEnabled)
	{
		return;
	}

	bPartEnabled = bEnabled;
	OnFocusableChanged.Broadcast(this);
}

void UAtlantisInspectPartComponent::CompleteInspection()
{
	if (bInspectionComplete)
	{
		return;
	}

	bInspectionComplete = true;
	OnInspectionCompleted.Broadcast(this);
	OnFocusableChanged.Broadcast(this);
}

///////////////
/// Queries ///
///////////////

bool UAtlantisInspectPartComponent::IsInspectionComplete() const
{
	// Preserve prototype behavior for unconfigured parts
	if (!DiscoveryReference.Discovery.DataTable &&
		DiscoveryReference.Discovery.RowName.IsNone() &&
		DiscoveryReference.InformationIds.IsEmpty() &&
		DiscoverySourceId.IsNone())
	{
		return bInspectionComplete;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!GameInstance)
	{
		return false;
	}

	const UDiscoverySubsystem* DiscoverySubsystem =
		GameInstance->GetSubsystem<UDiscoverySubsystem>();

	if (!DiscoverySubsystem)
	{
		return false;
	}

	return DiscoverySubsystem->HasAcquiredFromSource(
		DiscoveryReference,
		EDiscoverySourceType::Inspection,
		DiscoverySourceId
	);
}
