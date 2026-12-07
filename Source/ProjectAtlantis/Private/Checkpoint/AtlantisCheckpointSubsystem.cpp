// Copyright (c) 2026 ASGC

#include "Checkpoint/AtlantisCheckpointSubsystem.h"

#include "Checkpoint/AtlantisCheckpoint.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisCheckpoint, Log, All);

bool UAtlantisCheckpointSubsystem::TryActivate(AAtlantisCheckpoint* Checkpoint)
{
	if (Checkpoint == nullptr || Checkpoint == ActiveCheckpoint.Get())
	{
		return false;
	}

	const AAtlantisCheckpoint* Active = ActiveCheckpoint.Get();
	if (Active != nullptr && Checkpoint->GetOrder() <= Active->GetOrder())
	{
		return false;
	}

	ActiveCheckpoint = Checkpoint;
	UE_LOG(LogAtlantisCheckpoint, Log, TEXT("[%hs] Active checkpoint: %s (Order %d)."), __FUNCTION__, *Checkpoint->GetName(), Checkpoint->GetOrder());
	OnCheckpointActivated.Broadcast(Checkpoint);
	return true;
}

bool UAtlantisCheckpointSubsystem::GetRespawnTransform(FTransform& OutTransform) const
{
	const AAtlantisCheckpoint* Active = ActiveCheckpoint.Get();
	if (Active == nullptr)
	{
		return false;
	}
	OutTransform = Active->GetSpawnTransform();
	return true;
}
