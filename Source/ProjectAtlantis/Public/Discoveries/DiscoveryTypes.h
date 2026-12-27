#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "DiscoveryTypes.generated.h"

/////////////
/// Enums ///
/////////////

/// Classification of a Discovery
UENUM(BlueprintType)
enum class EDiscoveryCategory : uint8
{
    Person, // Characters and other individuals
    Place, // Locations, districts and landmarks
    Thing, // Physical objects, systems and inventory items
    Idea // Concepts, conclusions and abstract knowledge
};

/// Method through which the player acquires knowledge
UENUM(BlueprintType)
enum class EDiscoverySourceType : uint8
{
    Pickup, // Acquiring physical inventory items
    Exploration, // Discovering locations
    Interaction, // Interacting with objects or systems
    Examination, // Examining things in the world
    Inspection, // Closely inspecting objects or their parts
    Dialogue, // Conversing with NPCs
    Eavesdropping, // Overhearing conversations
    Witnessing, // Witnessing events, behaviors or circumstances
    Eureka, // Combining acquired Discoveries
    Scripted // Acquiring knowledge through scripted events
};

/// Outcome of a Discovery acquisition attempt
UENUM(BlueprintType)
enum class EDiscoveryOutcome : uint8
{
    Failed, // Invalid acquisition
    NoChange, // Valid acquisition without state changes
    Updated // Knowledge or acquisition history changed
};

/// Determines how a group of Discovery requirements is evaluated
UENUM(BlueprintType)
enum class EDiscoveryRequirementMode : uint8
{
    All, // Every requirement must be satisfied
    Any // At least one requirement must be satisfied
};

/////////////////////
/// Authored Data ///
/////////////////////

/// Defines a relationship revealed through acquired Discovery information
USTRUCT(BlueprintType)
struct FDiscoveryRelationship
{
    GENERATED_BODY()

    // Stable identifier for this relationship within its owning Discovery
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName RelationshipId = NAME_None;

    // Authored Discovery referenced by this relationship
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FDataTableRowHandle TargetDiscovery;

    // Description of how the Discoveries are related
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Description;

    // If the target Discovery should be presented as supporting knowledge
    // while retaining its independent state
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bConsolidate = false;
};

/// Defines an independently unlockable piece of information about a Discovery
USTRUCT(BlueprintType)
struct FDiscoveryInformation
{
    GENERATED_BODY()

    // Stable identifier for this information within its owning Discovery
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName InformationId = NAME_None;

    // Optional display title for this information
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Title;

    // Knowledge revealed to the player when this information is acquired
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Description;

    // Optional image associated with this information
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TSoftObjectPtr<UTexture2D> Image;

    // If acquiring this information qualifies for notable Discovery feedback
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bIsNotable = false;

    // Relationships revealed when this information is acquired
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FDiscoveryRelationship> Relationships;
};

/// Authored definition of a Discovery and its available information
/// The data table row name serves as the stable Discovery identifier
USTRUCT(BlueprintType)
struct FDiscoveryDefinition : public FTableRowBase
{
    GENERATED_BODY()

    // Classification of this Discovery
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    EDiscoveryCategory Category = EDiscoveryCategory::Idea;

    // Display title of this Discovery
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText Title;

    // All authored information that can be independently acquired
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FDiscoveryInformation> Information;
};

/// Defines the knowledge acquired through a gameplay action
USTRUCT(BlueprintType)
struct FDiscoveryReference
{
    GENERATED_BODY()

    // Authored Discovery to acquire or update
    UPROPERTY(EditAnywhere, BlueprintReadOnly,
        meta = (RowType = "/Script/ProjectAtlantis.DiscoveryDefinition"))
    FDataTableRowHandle Discovery;

    // Information to unlock within the referenced Discovery
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FName> InformationIds;
};

/// Defines acquired knowledge required for a gameplay condition
USTRUCT(BlueprintType)
struct FDiscoveryRequirement
{
    GENERATED_BODY()

    // Authored Discovery the player must have acquired
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        meta = (RowType = "/Script/ProjectAtlantis.DiscoveryDefinition"))
    FDataTableRowHandle Discovery;

    // Specific information required, or NAME_None if only the Discovery is required
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName InformationId = NAME_None;
};

/// Defines a group of Discovery requirements evaluated together
USTRUCT(BlueprintType)
struct FDiscoveryRequirementGroup
{
    GENERATED_BODY()

    // Evaluation mode for the requirements
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EDiscoveryRequirementMode Mode = EDiscoveryRequirementMode::All;

    // Knowledge requirements to evaluate
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FDiscoveryRequirement> Requirements;
};

/////////////////////
/// Runtime State ///
/////////////////////

/// Records a distinct acquisition source and the knowledge it contributed
USTRUCT(BlueprintType)
struct FDiscoveryAcquisition
{
    GENERATED_BODY()

    // Method through which the knowledge was acquired
    UPROPERTY(BlueprintReadOnly, SaveGame)
    EDiscoverySourceType SourceType = EDiscoverySourceType::Interaction;

    // Stable identifier for the acquisition source
    UPROPERTY(BlueprintReadOnly, SaveGame)
    FName SourceId = NAME_None;

    // Information contributed by this source, including previously known information
    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> InformationIds;

    // Discoveries combined through Eureka, empty for other acquisition methods
    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> InputDiscoveryIds;
};

/// Represents the player's acquired knowledge and history for a Discovery
USTRUCT(BlueprintType)
struct FDiscoveryState
{
    GENERATED_BODY()

    // Stable identifier referencing the authored Discovery definition
    UPROPERTY(BlueprintReadOnly, SaveGame)
    FName DiscoveryId = NAME_None;

    // Information currently known to the player
    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> AcquiredInformationIds;

    // Acquired information the player has reviewed
    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FName> ReviewedInformationIds;

    // Distinct acquisition sources and the information each contributed
    UPROPERTY(BlueprintReadOnly, SaveGame)
    TArray<FDiscoveryAcquisition> Acquisitions;
};