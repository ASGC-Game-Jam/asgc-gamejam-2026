// Copyright (c) 2026 ASGC

#include "Checkpoint/AtlantisCaughtComponent.h"

#include "AI/Detection/AtlantisDetectionComponent.h"
#include "AI/Detection/AtlantisDetectionSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Checkpoint/AtlantisCheckpointSubsystem.h"
#include "Core/AtlantisOxygenComponent.h"
#include "Core/AtlantisPlayerCharacter.h"
#include "Core/AtlantisPlayerController.h"
#include "Core/AtlantisPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Discoveries/Inspection/InspectorComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisCaught, Log, All);

UAtlantisCaughtComponent::UAtlantisCaughtComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAtlantisCaughtComponent::BeginPlay()
{
	Super::BeginPlay();

	const APlayerController* Controller = GetPlayerController();
	if (Controller == nullptr || !Controller->IsLocalController())
	{
		if (Controller == nullptr)
		{
			UE_LOG(LogAtlantisCaught, Warning, TEXT("[%hs] %s must be on a player controller, not %s; caught response is off."),
				__FUNCTION__, *GetName(), *GetNameSafe(GetOwner()));
		}
		return;
	}

	if (FadeOutDuration <= 0.f && FadeInDuration <= 0.f)
	{
		UE_LOG(LogAtlantisCaught, Warning, TEXT("[%hs] %s has no fade durations set; being caught will cut instantly. Set them on the Blueprint child."),
			__FUNCTION__, *GetName());
	}

	if (UAtlantisDetectionSubsystem* Detection = UWorld::GetSubsystem<UAtlantisDetectionSubsystem>(GetWorld()))
	{
		Detection->OnAnyStatusChanged.AddDynamic(this, &UAtlantisCaughtComponent::HandleAnyStatusChanged);
	}
}

void UAtlantisCaughtComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAtlantisDetectionSubsystem* Detection = UWorld::GetSubsystem<UAtlantisDetectionSubsystem>(GetWorld()))
	{
		Detection->OnAnyStatusChanged.RemoveDynamic(this, &UAtlantisCaughtComponent::HandleAnyStatusChanged);
	}
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SequenceTimer);
	}
	Super::EndPlay(EndPlayReason);
}

APlayerController* UAtlantisCaughtComponent::GetPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

void UAtlantisCaughtComponent::HandleAnyStatusChanged(UAtlantisDetectionComponent* Detection, EMonsterStatus OldStatus, EMonsterStatus NewStatus)
{
	if (!bCaughtResponseEnabled || NewStatus != EMonsterStatus::Combat || Detection == nullptr)
	{
		return;
	}
	const APlayerController* Controller = GetPlayerController();
	if (Controller == nullptr || Controller->GetPawn() == nullptr || Detection->GetSuspect() != Controller->GetPawn())
	{
		return;
	}
	TriggerCaught();
}

void UAtlantisCaughtComponent::TriggerCaught()
{
	APlayerController* Controller = GetPlayerController();
	if (bSequenceRunning || Controller == nullptr || Controller->GetPawn() == nullptr)
	{
		return;
	}
	bSequenceRunning = true;
	UE_LOG(LogAtlantisCaught, Log, TEXT("[%hs] Player caught; respawning at the checkpoint."), __FUNCTION__);

	if (AAtlantisPlayerController* AtlantisController = Cast<AAtlantisPlayerController>(Controller))
	{
		bControlsWereEnabled = AtlantisController->AreControlsEnabled();
		AtlantisController->DisableAllControls();
	}

	if (Controller->PlayerCameraManager != nullptr)
	{
		Controller->PlayerCameraManager->StartCameraFade(0.f, 1.f, FadeOutDuration, FadeColor, bFadeAudio, /*bHoldWhenFinished*/ true);
	}

	OnCaught.Broadcast();
	RunAfter(FadeOutDuration, &UAtlantisCaughtComponent::HandleFadedOut);
}

void UAtlantisCaughtComponent::HandleFadedOut()
{
	RespawnPlayer();
	RunAfter(FadedHoldDuration, &UAtlantisCaughtComponent::HandleHoldFinished);
}

void UAtlantisCaughtComponent::HandleHoldFinished()
{
	APlayerController* Controller = GetPlayerController();
	if (Controller != nullptr && Controller->PlayerCameraManager != nullptr)
	{
		Controller->PlayerCameraManager->StartCameraFade(1.f, 0.f, FadeInDuration, FadeColor, bFadeAudio, /*bHoldWhenFinished*/ false);
	}
	RunAfter(FadeInDuration, &UAtlantisCaughtComponent::HandleFadedIn);
}

void UAtlantisCaughtComponent::HandleFadedIn()
{
	APlayerController* Controller = GetPlayerController();
	if (Controller != nullptr && Controller->PlayerCameraManager != nullptr)
	{
		Controller->PlayerCameraManager->StopCameraFade();
	}
	if (AAtlantisPlayerController* AtlantisController = Cast<AAtlantisPlayerController>(Controller))
	{
		if (bControlsWereEnabled)
		{
			AtlantisController->EnableAllControls();
		}
	}
	bSequenceRunning = false;
	OnRespawned.Broadcast();
}

void UAtlantisCaughtComponent::RespawnPlayer()
{
	APlayerController* Controller = GetPlayerController();
	APawn* Pawn = Controller != nullptr ? Controller->GetPawn() : nullptr;
	if (Pawn == nullptr)
	{
		return;
	}

	// Close anything that holds the player in place (inspect screen), wherever the inspector lives.
	UAtlantisInspectorComponent* Inspector = Pawn->FindComponentByClass<UAtlantisInspectorComponent>();
	if (Inspector == nullptr)
	{
		Inspector = Controller->FindComponentByClass<UAtlantisInspectorComponent>();
	}
	if (Inspector != nullptr && Inspector->IsInspecting())
	{
		Inspector->EndInspect();
	}

	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Character->UnCrouch();
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}
	}

	FTransform RespawnTransform;
	const UAtlantisCheckpointSubsystem* Checkpoints = UWorld::GetSubsystem<UAtlantisCheckpointSubsystem>(GetWorld());
	if (Checkpoints != nullptr && Checkpoints->GetRespawnTransform(RespawnTransform))
	{
		Pawn->TeleportTo(RespawnTransform.GetLocation(), RespawnTransform.Rotator());
	}
	else if (AAtlantisPlayerCharacter* PlayerCharacter = Cast<AAtlantisPlayerCharacter>(Pawn))
	{
		UE_LOG(LogAtlantisCaught, Warning, TEXT("[%hs] No active checkpoint; respawning at the level start. Place an Atlantis Checkpoint marked Start Active."),
			__FUNCTION__);
		PlayerCharacter->MoveToStart();
	}
	Controller->SetControlRotation(Pawn->GetActorRotation());

	if (bRefillOxygen)
	{
		const AAtlantisPlayerState* PlayerState = Controller->GetPlayerState<AAtlantisPlayerState>();
		if (UAtlantisOxygenComponent* Oxygen = PlayerState != nullptr ? PlayerState->GetOxygenComponent() : nullptr)
		{
			Oxygen->RestoreOxygen(0.f, /*bRestoreFullFlag*/ true);
		}
	}

	if (UAtlantisDetectionSubsystem* Detection = UWorld::GetSubsystem<UAtlantisDetectionSubsystem>(GetWorld()))
	{
		Detection->ResetEnemiesFor(Pawn, bReturnEnemiesHome);
	}
}

void UAtlantisCaughtComponent::RunAfter(float Delay, void (UAtlantisCaughtComponent::*Callback)())
{
	if (Delay <= 0.f)
	{
		(this->*Callback)();
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(SequenceTimer, this, Callback, Delay, /*bLoop*/ false);
}
