#include "Discoveries/DiscoverySubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogDiscovery, Log, All);

///////////////
// Lifecycle //
///////////////

void UDiscoverySubsystem::Initialize(
    FSubsystemCollectionBase& Collection
)
{
    Super::Initialize(Collection);

    DiscoveryTable = LoadObject<UDataTable>(
        nullptr,
        TEXT("/Game/ProjectAtlantis/Discoveries/DT_Discoveries.DT_Discoveries")
    );

    if (!DiscoveryTable)
    {
        UE_LOG(
            LogDiscovery,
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

/////////////////
// Definitions //
/////////////////

bool UDiscoverySubsystem::GetDiscoveryDefinition(
    FName DiscoveryId,
    FDiscoveryDefinition& OutDefinition
) const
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

/////////////////
// Acquisition //
/////////////////

EDiscoveryOutcome UDiscoverySubsystem::AcquireDiscovery(
    FName DiscoveryId,
    const TArray<FName>& InformationIds,
    EDiscoverySourceType SourceType,
    FName SourceId,
    const TArray<FName>& InputDiscoveryIds
)
{
    FDiscoveryDefinition Definition;

    // Validate the Discovery, information and acquisition source
    if (!GetDiscoveryDefinition(DiscoveryId, Definition) ||
        InformationIds.IsEmpty() ||
        SourceId.IsNone())
    {
        LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Failed);
        return EDiscoveryOutcome::Failed;
    }

    // Validate information before modifying player state
    TArray<FName> ValidatedInformationIds;
    for (const FName InformationId : InformationIds)
    {
        const bool bInformationExists =
            Definition.Information.ContainsByPredicate(
                [InformationId](const FDiscoveryInformation& Information)
                {
                    return Information.InformationId == InformationId;
                }
            );

        if (InformationId.IsNone() || !bInformationExists)
        {
            LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Failed);
            return EDiscoveryOutcome::Failed;
        }

        ValidatedInformationIds.AddUnique(InformationId);
    }

    // Validate Eureka inputs
    TArray<FName> ValidatedInputIds;
    if (SourceType == EDiscoverySourceType::Eureka)
    {
        if (InputDiscoveryIds.Num() != 2 ||
            InputDiscoveryIds[0] == InputDiscoveryIds[1])
        {
            LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Failed);
            return EDiscoveryOutcome::Failed;
        }

        for (const FName InputId : InputDiscoveryIds)
        {
            if (InputId.IsNone() || !HasDiscovery(InputId))
            {
                LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Failed);
                return EDiscoveryOutcome::Failed;
            }

            ValidatedInputIds.AddUnique(InputId);
        }

        // Normalize input order so reversed combinations share the same source
        ValidatedInputIds.Sort(FNameLexicalLess());
    }
    else if (!InputDiscoveryIds.IsEmpty())
    {
        LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Failed);
        return EDiscoveryOutcome::Failed;
    }

    // Create or retrieve acquired Discovery state
    const bool bNewDiscovery = !HasDiscovery(DiscoveryId);
    FDiscoveryState& State = AcquiredDiscoveries.FindOrAdd(DiscoveryId);
    State.DiscoveryId = DiscoveryId;
    bool bChanged = bNewDiscovery;

    // Track newly unlocked information for event notifications
    TArray<FName> NewlyUnlockedInformationIds;
    for (const FName InformationId : ValidatedInformationIds)
    {
        if (!State.AcquiredInformationIds.Contains(InformationId))
        {
            State.AcquiredInformationIds.Add(InformationId);
            NewlyUnlockedInformationIds.Add(InformationId);

            bChanged = true;
        }
    }

    // Identify an existing acquisition from the same source
    FDiscoveryAcquisition* Acquisition =
        State.Acquisitions.FindByPredicate(
            [SourceType, SourceId, &ValidatedInputIds](
                const FDiscoveryAcquisition& Existing)
            {
                return Existing.SourceType == SourceType &&
                    Existing.SourceId == SourceId &&
                    Existing.InputDiscoveryIds == ValidatedInputIds;
            }
        );

    // Preserve distinct acquisition sources
    if (!Acquisition)
    {
        Acquisition = &State.Acquisitions.AddDefaulted_GetRef();

        Acquisition->SourceType = SourceType;
        Acquisition->SourceId = SourceId;
        Acquisition->InputDiscoveryIds = ValidatedInputIds;

        bChanged = true;
    }

    // Preserve the information contributed by each source
    for (const FName InformationId : ValidatedInformationIds)
    {
        if (!Acquisition->InformationIds.Contains(InformationId))
        {
            Acquisition->InformationIds.Add(InformationId);

            bChanged = true;
        }
    }

    // Avoid broadcasting events for repeated acquisitions
    if (!bChanged)
    {
        LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::NoChange);
        return EDiscoveryOutcome::NoChange;
    }

    LogAcquisition(DiscoveryId, SourceType, SourceId, EDiscoveryOutcome::Updated);
    LogDiscoveryState(State);

    // Broadcast events after all acquisition state has been committed
    if (bNewDiscovery)
    {
        OnDiscoveryAcquired.Broadcast(DiscoveryId);
    }

    for (const FName InformationId : NewlyUnlockedInformationIds)
    {
        const FDiscoveryInformation* Information =
            Definition.Information.FindByPredicate(
                [InformationId](const FDiscoveryInformation& Entry)
                {
                    return Entry.InformationId == InformationId;
                }
            );

        if (Information)
        {
            OnInformationUnlocked.Broadcast(
                DiscoveryId,
                InformationId,
                Information->bIsNotable
            );
        }
    }

    OnDiscoveryStateChanged.Broadcast(DiscoveryId);

    return EDiscoveryOutcome::Updated;
}

EDiscoveryOutcome UDiscoverySubsystem::AcquireDiscoveryFromReference(
    const FDiscoveryReference& Reference,
    EDiscoverySourceType SourceType,
    FName SourceId,
    const TArray<FName>& InputDiscoveryIds)
{
    // Only accept references to the canonical Discovery table
    if (!DiscoveryTable ||
        Reference.Discovery.DataTable != DiscoveryTable.Get())
    {
        LogAcquisition(Reference.Discovery.RowName, SourceType, SourceId, EDiscoveryOutcome::Failed);
        return EDiscoveryOutcome::Failed;
    }

    return AcquireDiscovery(
        Reference.Discovery.RowName,
        Reference.InformationIds,
        SourceType,
        SourceId,
        InputDiscoveryIds
    );
}

/////////////
// Queries //
/////////////

bool UDiscoverySubsystem::HasDiscovery(
    FName DiscoveryId) const
{
    return AcquiredDiscoveries.Contains(DiscoveryId);
}

bool UDiscoverySubsystem::HasInformation(
    FName DiscoveryId,
    FName InformationId) const
{
    const FDiscoveryState* State = AcquiredDiscoveries.Find(DiscoveryId);

    return State && State->AcquiredInformationIds.Contains(InformationId);
}

bool UDiscoverySubsystem::IsRequirementSatisfied(
    const FDiscoveryRequirement& Requirement) const
{
    // Reject references outside the canonical Discovery table
    if (!DiscoveryTable ||
        Requirement.Discovery.DataTable != DiscoveryTable.Get() ||
        Requirement.Discovery.RowName.IsNone())
    {
        return false;
    }

    const FName DiscoveryId = Requirement.Discovery.RowName;

    // An unspecified information ID requires only general awareness
    if (Requirement.InformationId.IsNone())
    {
        return HasDiscovery(DiscoveryId);
    }

    return HasInformation(
        DiscoveryId,
        Requirement.InformationId
    );
}

bool UDiscoverySubsystem::IsRequirementGroupSatisfied(
    const FDiscoveryRequirementGroup& Group) const
{
    switch (Group.Mode)
    {
    case EDiscoveryRequirementMode::All:

        // Reject the group as soon as a requirement fails
        for (const FDiscoveryRequirement& Requirement : Group.Requirements)
        {
            if (!IsRequirementSatisfied(Requirement))
            {
                return false;
            }
        }

        // Allow empty groups to represent unrestricted gameplay
        return true;

    case EDiscoveryRequirementMode::Any:

        // Accept the group as soon as a requirement succeeds
        for (const FDiscoveryRequirement& Requirement : Group.Requirements)
        {
            if (IsRequirementSatisfied(Requirement))
            {
                return true;
            }
        }

        // No satisfied alternatives exist, including empty groups
        return false;

    default:

        // Reject unsupported evaluation modes
        return false;
    }
}

bool UDiscoverySubsystem::HasAcquiredFromSource(
    const FDiscoveryReference& Reference,
    EDiscoverySourceType SourceType,
    FName SourceId) const
{
    if (!DiscoveryTable ||
        Reference.Discovery.DataTable != DiscoveryTable ||
        Reference.Discovery.RowName.IsNone() ||
        Reference.InformationIds.IsEmpty() ||
        SourceId.IsNone())
    {
        return false;
    }

    const FDiscoveryState* State =
        AcquiredDiscoveries.Find(Reference.Discovery.RowName);

    if (!State)
    {
        return false;
    }

    for (const FDiscoveryAcquisition& Acquisition : State->Acquisitions)
    {
        if (Acquisition.SourceType != SourceType ||
            Acquisition.SourceId != SourceId)
        {
            continue;
        }

        bool bHasAllInformation = true;

        for (const FName InformationId : Reference.InformationIds)
        {
            if (!Acquisition.InformationIds.Contains(InformationId))
            {
                bHasAllInformation = false;
                break;
            }
        }

        if (bHasAllInformation)
        {
            return true;
        }
    }

    return false;
}

bool UDiscoverySubsystem::GetDiscoveryState(
    FName DiscoveryId,
    FDiscoveryState& OutState) const
{
    const FDiscoveryState* State = AcquiredDiscoveries.Find(DiscoveryId);

    if (!State)
    {
        OutState = FDiscoveryState();
        return false;
    }

    OutState = *State;
    return true;
}

TArray<FDiscoveryState> UDiscoverySubsystem::GetAcquiredDiscoveries() const
{
    TArray<FDiscoveryState> States;

    AcquiredDiscoveries.GenerateValueArray(States);

    // Return states in a deterministic order
    States.Sort(
        [](const FDiscoveryState& A, const FDiscoveryState& B)
        {
            return A.DiscoveryId.LexicalLess(B.DiscoveryId);
        }
    );

    return States;
}

///////////////////
/// Diagnostics ///
///////////////////

void UDiscoverySubsystem::LogAcquisition(
    FName DiscoveryId,
    EDiscoverySourceType SourceType,
    FName SourceId,
    EDiscoveryOutcome Outcome) const
{
    static constexpr TCHAR Format[] = TEXT("Discovery Acquisition=%s | SourceType=%s | SourceId=%s | Outcome=%s");

    const FString DiscoveryName = DiscoveryId.ToString();
    const FString SourceTypeName = UEnum::GetValueAsString(SourceType);
    const FString SourceName = SourceId.ToString();
    const FString OutcomeName = UEnum::GetValueAsString(Outcome);

    if (Outcome == EDiscoveryOutcome::Failed)
    {
        UE_LOG(LogDiscovery, Warning, Format, *DiscoveryName, *SourceTypeName, *SourceName, *OutcomeName);
        return;
    }

    UE_LOG(LogDiscovery, Log, Format, *DiscoveryName, *SourceTypeName, *SourceName, *OutcomeName);
}

void UDiscoverySubsystem::LogDiscoveryState(const FDiscoveryState& State) const
{
    UE_LOG(LogDiscovery, Log, TEXT("Discovery: %s"), *State.DiscoveryId.ToString());
    UE_LOG(LogDiscovery, Log, TEXT("Acquired Information (%d)"), State.AcquiredInformationIds.Num());

    for (const FName InformationId : State.AcquiredInformationIds)
    {
        UE_LOG(LogDiscovery, Log, TEXT("    %s"), *InformationId.ToString());
    }

    UE_LOG(LogDiscovery, Log, TEXT("Acquisition Sources (%d)"), State.Acquisitions.Num());

    for (const FDiscoveryAcquisition& RecordedAcquisition : State.Acquisitions)
    {
        UE_LOG(LogDiscovery, Log, TEXT("    %s | %s"),
               *UEnum::GetValueAsString(RecordedAcquisition.SourceType),
               *RecordedAcquisition.SourceId.ToString()
        );

        for (const FName InformationId : RecordedAcquisition.InformationIds)
        {
            UE_LOG(LogDiscovery, Log, TEXT("        %s"), *InformationId.ToString());
        }
    }
}