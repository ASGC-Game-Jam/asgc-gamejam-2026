#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "DiscoveryTypes.generated.h"

// Enumerations

UENUM(BlueprintType)
enum class EDiscoveryCategory : uint8
{
    Person,
    Place,
    Thing,
    Idea
};

UENUM(BlueprintType)
enum class EDiscoverySourceType : uint8
{
    Pickup,
    Exploration,
    Interaction,
    Examination,
    Inspection,
    Dialogue,
    Eavesdropping,
    Observation,
    Eureka,
    Scripted
};

// Authored Data

USTRUCT(BlueprintType)
struct FDiscoveryRelationship
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName RelationshipId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FDataTableRowHandle TargetDiscovery;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bConsolidate = false;
};

USTRUCT(BlueprintType)
struct FDiscoveryInformation
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName InformationId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TSoftObjectPtr<UTexture2D> Image;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bIsNotable = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FDiscoveryRelationship> Relationships;
};

USTRUCT(BlueprintType)
struct FDiscoveryDefinition : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EDiscoveryCategory Category = EDiscoveryCategory::Idea;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FDiscoveryInformation> Information;
};

// Runtime State

USTRUCT(BlueprintType)
struct FDiscoveryAcquisition
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, SaveGame)
    EDiscoverySourceType SourceType = EDiscoverySourceType::Interaction;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    FName SourceId = NAME_None;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> InformationIds;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> InputDiscoveryIds;
};

USTRUCT(BlueprintType)
struct FDiscoveryState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, SaveGame)
    FName DiscoveryId = NAME_None;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> AcquiredInformationIds;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> ReviewedInformationIds;

    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FDiscoveryAcquisition> Acquisitions;
};