// Copyright (c) 2026 ASGC

#include "Checkpoint/AtlantisCheckpoint.h"

#include "Checkpoint/AtlantisCheckpointSubsystem.h"
#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

AAtlantisCheckpoint::AAtlantisCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootComponent);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);

	SpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(RootComponent);

#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Billboard = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Billboard")))
	{
		Billboard->SetupAttachment(RootComponent);
	}
#endif
}

void AAtlantisCheckpoint::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AAtlantisCheckpoint::HandleTriggerOverlap);

	if (bStartActive)
	{
		if (UAtlantisCheckpointSubsystem* Subsystem = UWorld::GetSubsystem<UAtlantisCheckpointSubsystem>(GetWorld()))
		{
			Subsystem->TryActivate(this);
		}
	}
}

FTransform AAtlantisCheckpoint::GetSpawnTransform() const
{
	return SpawnPoint->GetComponentTransform();
}

void AAtlantisCheckpoint::HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn == nullptr || !Pawn->IsPlayerControlled())
	{
		return;
	}
	if (UAtlantisCheckpointSubsystem* Subsystem = UWorld::GetSubsystem<UAtlantisCheckpointSubsystem>(GetWorld()))
	{
		Subsystem->TryActivate(this);
	}
}
