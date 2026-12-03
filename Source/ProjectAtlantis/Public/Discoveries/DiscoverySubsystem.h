#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Discoveries/DiscoveryTypes.h"
#include "DiscoverySubsystem.generated.h"

UCLASS()
class PROJECTATLANTIS_API UDiscoverySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection ) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Discoveries")
	bool GetDiscoveryDefinition(FName DiscoveryId, FDiscoveryDefinition& OutDefinition) const;

private:
	UPROPERTY()
	TObjectPtr<UDataTable> DiscoveryTable;

	UPROPERTY()
	TMap<FName, FDiscoveryState> AcquiredDiscoveries;
};