// Copyright (c) 2026 ASGC

#include "AI/Detection/AtlantisDetectionSubsystem.h"

#include "AIController.h"
#include "AI/Detection/AtlantisDetectionComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"

void UAtlantisDetectionSubsystem::Register(UAtlantisDetectionComponent* Detection)
{
	if (Detection != nullptr)
	{
		Detections.AddUnique(Detection);
	}
}

void UAtlantisDetectionSubsystem::Unregister(UAtlantisDetectionComponent* Detection)
{
	Detections.Remove(Detection);
}

void UAtlantisDetectionSubsystem::NotifyStatusChanged(UAtlantisDetectionComponent* Detection, EMonsterStatus OldStatus, EMonsterStatus NewStatus)
{
	OnAnyStatusChanged.Broadcast(Detection, OldStatus, NewStatus);
}

void UAtlantisDetectionSubsystem::ResetEnemiesFor(AActor* Target, bool bReturnHome)
{
	// Copy: forgetting broadcasts status changes, and a listener could (un)register enemies meanwhile.
	const TArray<TWeakObjectPtr<UAtlantisDetectionComponent>> Snapshot = Detections;
	for (const TWeakObjectPtr<UAtlantisDetectionComponent>& WeakDetection : Snapshot)
	{
		UAtlantisDetectionComponent* Detection = WeakDetection.Get();
		if (Detection == nullptr)
		{
			continue;
		}

		Detection->ForgetTarget(Target);

		FTransform Home;
		if (!bReturnHome || !Detection->GetHomeTransform(Home))
		{
			continue;
		}

		AAIController* Controller = Cast<AAIController>(Detection->GetOwner());
		APawn* EnemyPawn = Controller != nullptr ? Controller->GetPawn() : nullptr;
		if (EnemyPawn == nullptr)
		{
			continue;
		}

		Controller->StopMovement();
		EnemyPawn->TeleportTo(Home.GetLocation(), Home.Rotator());
		if (UPawnMovementComponent* Movement = EnemyPawn->GetMovementComponent())
		{
			Movement->StopMovementImmediately();
		}
	}
}
