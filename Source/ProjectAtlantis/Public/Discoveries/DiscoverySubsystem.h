#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Discoveries/DiscoveryTypes.h"
#include "DiscoverySubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FOnDiscoveryAcquired,
    FName, DiscoveryId
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
    FOnInformationUnlocked,
    FName, DiscoveryId,
    FName, InformationId,
    bool, bIsNotable
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FOnDiscoveryStateChanged,
    FName, DiscoveryId
);

/// Manages authored Discovery definitions, acquired knowledge
/// and acquisition history throughout the game instance
UCLASS()
class PROJECTATLANTIS_API UDiscoverySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    /////////////////
    /// Lifecycle ///
    /////////////////

    /// Loads authored Discovery definitions
    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    /// Clears acquired Discovery state and releases authored data
    virtual void Deinitialize() override;

    ///////////////////
    /// Definitions ///
    ///////////////////

    /// Retrieves the authored definition of a Discovery
    /// @param DiscoveryId Authored Discovery row name
    /// @param OutDefinition Retrieved definition or default value if not found
    /// @return True if the Discovery definition exists
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Definitions"
    )
    bool GetDiscoveryDefinition(
        FName DiscoveryId,
        FDiscoveryDefinition& OutDefinition
    ) const;

    ///////////////////
    /// Acquisition ///
    ///////////////////

    /// Acquires a Discovery or updates existing knowledge
    /// while preserving acquisition history
    /// @param DiscoveryId Authored Discovery row name
    /// @param InformationIds Information to unlock
    /// @param SourceType Method of acquisition
    /// @param SourceId Stable identifier for the acquisition source
    /// @param InputDiscoveryIds Eureka inputs, empty otherwise
    /// @return Outcome of the acquisition attempt
    UFUNCTION(
        BlueprintCallable,
        Category = "Atlantis|Discoveries|Acquisition",
        meta = (AutoCreateRefTerm = "InformationIds,InputDiscoveryIds")
    )
    EDiscoveryOutcome AcquireDiscovery(
        FName DiscoveryId,
        const TArray<FName>& InformationIds,
        EDiscoverySourceType SourceType,
        FName SourceId,
        const TArray<FName>& InputDiscoveryIds
    );

    /// Acquires knowledge using an authored Discovery reference
    ///
    /// @param Reference Discovery and information to acquire
    /// @param SourceType Method of acquisition
    /// @param SourceId Stable identifier for the acquisition source
    /// @param InputDiscoveryIds Eureka inputs, empty otherwise
    /// @return Outcome of the acquisition attempt
    UFUNCTION(
        BlueprintCallable,
        Category = "Atlantis|Discoveries|Acquisition",
        meta = (AutoCreateRefTerm = "InputDiscoveryIds")
    )
    EDiscoveryOutcome AcquireDiscoveryFromReference(
        const FDiscoveryReference& Reference,
        EDiscoverySourceType SourceType,
        FName SourceId,
        const TArray<FName>& InputDiscoveryIds
    );

    ///////////////
    /// Queries ///
    ///////////////

    /// Returns true if the player has acquired a Discovery
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Queries"
    )
    bool HasDiscovery(FName DiscoveryId) const;

    /// Checks if the player has acquired specific information about a Discovery
    /// @param DiscoveryId Discovery containing the information
    /// @param InformationId Identifier of the information to check
    /// @return True if the information has been acquired
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Queries"
    )
    bool HasInformation(
        FName DiscoveryId,
        FName InformationId
    ) const;

    /// Checks if a source has contributed the referenced knowledge
    /// @param Reference Discovery and information to check
    /// @param SourceType Method of acquisition
    /// @param SourceId Stable identifier for the acquisition source
    /// @return True if the source has contributed all referenced information
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Queries"
    )
    bool HasAcquiredFromSource(
        const FDiscoveryReference& Reference,
        EDiscoverySourceType SourceType,
        FName SourceId
    ) const;

    /// Retrieves the player's acquired state for a Discovery
    /// @param DiscoveryId Discovery to retrieve
    /// @param OutState Retrieved state or default value if not acquired
    /// @return True if the Discovery has been acquired
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Queries"
    )
    bool GetDiscoveryState(
        FName DiscoveryId,
        FDiscoveryState& OutState
    ) const;

    /// Returns a copy of all acquired Discovery states sorted by Discovery ID
    /// @return Array of acquired Discovery states sorted by Discovery ID
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Queries"
    )
    TArray<FDiscoveryState> GetAcquiredDiscoveries() const;

    ////////////////////
    /// Requirements ///
    ////////////////////

    /// Evaluates a Discovery requirement against acquired player knowledge
    /// @param Requirement Authored Discovery requirement to evaluate
    /// @return True if the required knowledge has been acquired
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Requirements"
    )
    bool IsRequirementSatisfied(
        const FDiscoveryRequirement& Requirement
    ) const;

    /// Evaluates a group of Discovery requirements against acquired player knowledge
    /// @param Group Authored requirement group to evaluate
    /// @return True if the requirements satisfy the group's evaluation mode
    UFUNCTION(
        BlueprintPure,
        Category = "Atlantis|Discoveries|Requirements"
    )
    bool IsRequirementGroupSatisfied(
        const FDiscoveryRequirementGroup& Group
    ) const;

    //////////////
    /// Events ///
    //////////////

    /// Broadcast when a Discovery is acquired for the first time
    UPROPERTY(
        BlueprintAssignable,
        Category = "Atlantis|Discoveries|Events"
    )
    FOnDiscoveryAcquired OnDiscoveryAcquired;

    /// Broadcast for each newly unlocked piece of information
    UPROPERTY(
        BlueprintAssignable,
        Category = "Atlantis|Discoveries|Events"
    )
    FOnInformationUnlocked OnInformationUnlocked;

    /// Broadcast when acquired knowledge or acquisition history changes
    UPROPERTY(
        BlueprintAssignable,
        Category = "Atlantis|Discoveries|Events"
    )
    FOnDiscoveryStateChanged OnDiscoveryStateChanged;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend struct FDiscoverySubsystemFixture;
#endif

    ///////////////////
    /// Diagnostics ///
    ///////////////////

    /// Logs the outcome of one acquisition attempt
    /// @param DiscoveryId Discovery requested by the attempt
    /// @param SourceType Method of acquisition
    /// @param SourceId Stable identifier for the acquisition source
    /// @param Outcome Result of the attempt
    void LogAcquisition(
        FName DiscoveryId,
        EDiscoverySourceType SourceType,
        FName SourceId,
        EDiscoveryOutcome Outcome
    ) const;

    /// Logs acquired knowledge and its acquisition history
    /// @param State Discovery state to log
    void LogDiscoveryState(
        const FDiscoveryState& State
    ) const;

    /////////////////////
    /// Authored Data ///
    /////////////////////

    /// Data table containing all authored Discovery definitions
    UPROPERTY()
    TObjectPtr<UDataTable> DiscoveryTable;

    /////////////////////
    /// Runtime State ///
    /////////////////////

    /// Acquired Discovery states indexed by Discovery ID
    UPROPERTY()
    TMap<FName, FDiscoveryState> AcquiredDiscoveries;
};