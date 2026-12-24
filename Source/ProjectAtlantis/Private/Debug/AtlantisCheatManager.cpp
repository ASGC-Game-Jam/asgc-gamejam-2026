// Copyright (c) 2026 ASGC

#include "Debug/AtlantisCheatManager.h"
#include "Checkpoint/AtlantisCaughtComponent.h"
#include "Debug/AtlantisDebugMenuSettings.h"
#include "Core/AtlantisPlayerController.h"

UAtlantisCheatManager::UAtlantisCheatManager()
{
	FAtlantisDebugAction Action;
	Action.Label = NSLOCTEXT("AtlantisDebug", "RestartGame", "Restart Game");
	Action.Command = TEXT("RestartGame");
	DebugActions.Add(Action);

	FAtlantisDebugAction RespawnAction;
	RespawnAction.Label = NSLOCTEXT("AtlantisDebug", "RespawnAtCheckpoint", "Respawn At Checkpoint");
	RespawnAction.Command = TEXT("RespawnAtCheckpoint");
	DebugActions.Add(RespawnAction);
}

void UAtlantisCheatManager::RespawnAtCheckpoint()
{
	const AActor* Controller = Cast<AActor>(GetOuter());
	if (UAtlantisCaughtComponent* Caught = Controller != nullptr ? Controller->FindComponentByClass<UAtlantisCaughtComponent>() : nullptr)
	{
		Caught->TriggerCaught();
	}
}

void UAtlantisCheatManager::RestartGame()
{
	if (AAtlantisPlayerController* Controller = Cast<AAtlantisPlayerController>(GetOuter()))
	{
		Controller->RequestDebugRestart();
	}
}

TArray<FAtlantisDebugAction> UAtlantisCheatManager::GetDebugActions_Implementation() const
{
	if (!UAtlantisDebugMenuSettings::IsAvailable())
	{
		return {};
	}
	return DebugActions;
}
