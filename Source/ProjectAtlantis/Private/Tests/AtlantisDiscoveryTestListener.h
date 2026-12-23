#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AtlantisDiscoveryTestListener.generated.h"

UCLASS()
class UAtlantisDiscoveryTestListener : public UObject
{
	GENERATED_BODY()

public:
	TArray<FName> AcquiredDiscoveryIds;
	TArray<FName> UnlockedDiscoveryIds;
	TArray<FName> UnlockedInformationIds;
	TArray<FName> ChangedDiscoveryIds;
	TArray<bool> NotableFlags;

	TFunction<void(FName)> OnEventReceived;

	UFUNCTION()
	void HandleDiscoveryAcquired(FName DiscoveryId)
	{
		AcquiredDiscoveryIds.Add(DiscoveryId);

		if (OnEventReceived)
		{
			OnEventReceived(DiscoveryId);
		}
	}

	UFUNCTION()
	void HandleInformationUnlocked(
		FName DiscoveryId,
		FName InformationId,
		bool bIsNotable)
	{
		UnlockedDiscoveryIds.Add(DiscoveryId);
		UnlockedInformationIds.Add(InformationId);
		NotableFlags.Add(bIsNotable);

		if (OnEventReceived)
		{
			OnEventReceived(DiscoveryId);
		}
	}

	UFUNCTION()
	void HandleDiscoveryStateChanged(FName DiscoveryId)
	{
		ChangedDiscoveryIds.Add(DiscoveryId);

		if (OnEventReceived)
		{
			OnEventReceived(DiscoveryId);
		}
	}
};
