#include "Discoveries/DiscoverySubsystem.h"

void UDiscoverySubsystem::Initialize(
	FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	DiscoveryTable = LoadObject<UDataTable>(
		nullptr,
		TEXT("/Game/ProjectAtlantis/Discoveries/DT_Discoveries.DT_Discoveries")
	);

	if (!DiscoveryTable)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Failed to load Discovery Data Table")
		);
	}
}

void UDiscoverySubsystem::Deinitialize()
{
	AcquiredDiscoveries.Reset();
	DiscoveryTable = nullptr;

	Super::Deinitialize();
}

bool UDiscoverySubsystem::GetDiscoveryDefinition(
	FName DiscoveryId,
	FDiscoveryDefinition& OutDefinition) const
{
	OutDefinition = FDiscoveryDefinition();

	if (!DiscoveryTable || DiscoveryId.IsNone())
	{
		return false;
	}

	const FDiscoveryDefinition* Definition =
		DiscoveryTable->FindRow<FDiscoveryDefinition>(
			DiscoveryId,
			TEXT("GetDiscoveryDefinition"),
			false
		);

	if (!Definition)
	{
		return false;
	}

	OutDefinition = *Definition;
	return true;
}