// Copyright (c) 2026 ASGC

#include "Core/AtlantisOxygenComponent.h"
#include "Analytics/GameplayAnalyticsSubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/GuardValue.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"


UAtlantisOxygenComponent::UAtlantisOxygenComponent()
{
	PrimaryComponentTick.bCanEverTick = false; //Does it tick?!

	SetIsReplicatedByDefault(true);
}

void UAtlantisOxygenComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UAtlantisOxygenComponent, OxygenCapacity);
	DOREPLIFETIME(UAtlantisOxygenComponent, AllocatedOxygen);
	DOREPLIFETIME(UAtlantisOxygenComponent, CurrentOxygen);
	DOREPLIFETIME(UAtlantisOxygenComponent, bCriticalOxygen);
}

void UAtlantisOxygenComponent::BeginPlay()
{
	Super::BeginPlay();

	if (HasOwnerAuthority())
	{
		CurrentOxygen = OxygenCapacity;
		AllocatedOxygen = 0.f;

		UpdateOxygenThresholds();
		
		if (!IsConsumingOxygen())
		{
			StartOxygenRefill();
		}
	}

	if (UGameplayAnalyticsSubsystem* Analytics = GetAnalytics())
	{
		GameplayAnalytics = Analytics;
		for (const TCHAR* Metric : { TEXT("Oxygen:Consumed"), TEXT("Oxygen:Recovered"),
			TEXT("Oxygen:RequestedAmountFailed"), TEXT("Oxygen:RequestShortfall"),
			TEXT("Oxygen:CriticalDuration") })
		{
			Analytics->RegisterMetric(Metric, EGameplayAnalyticsAggregation::Sum);
		}
		for (const TCHAR* Metric : { TEXT("Oxygen:RequestFailed"), TEXT("Oxygen:RequestFailedBallast"),
			TEXT("Oxygen:CriticalEntered"), TEXT("Oxygen:CriticalRecovered") })
		{
			Analytics->RegisterMetric(Metric, EGameplayAnalyticsAggregation::Count);
		}
		ActiveAnalyticsTickHandle = Analytics->GetOnActiveGameplayTick().AddUObject(
			this, &UAtlantisOxygenComponent::OnActiveAnalyticsTick);
	}
}

void UAtlantisOxygenComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OxygenConsumptionTimerHandle);
		World->GetTimerManager().ClearTimer(OxygenRefillTimerHandle);
	}

	if (UGameplayAnalyticsSubsystem* Analytics = GameplayAnalytics.Get())
	{
		if (ActiveAnalyticsTickHandle.IsValid())
		{
			Analytics->GetOnActiveGameplayTick().Remove(ActiveAnalyticsTickHandle);
			ActiveAnalyticsTickHandle.Reset();
		}
	}
	GameplayAnalytics.Reset();

	Super::EndPlay(EndPlayReason);
}

void UAtlantisOxygenComponent::CopyStateTo(UAtlantisOxygenComponent& Target) const
{
	Target.OxygenCapacity = OxygenCapacity;
	Target.AllocatedOxygen = AllocatedOxygen;
	Target.CurrentOxygen = CurrentOxygen;
	Target.bCriticalOxygen = bCriticalOxygen;
}

bool UAtlantisOxygenComponent::SetOxygenCapacity(const float NewOxygenCapacity)
{
	if (!HasOwnerAuthority() || FMath::IsNearlyEqual(OxygenCapacity, NewOxygenCapacity))
	{
		return false;
	}

	const float OldOxygenCapacity = OxygenCapacity;
	OxygenCapacity = NewOxygenCapacity;

	OnRep_OxygenCapacity(OldOxygenCapacity);
	
	return true;
}

bool UAtlantisOxygenComponent::RequestIncreaseOxygenCapacity(const float O2CapacityAmount)
{
	if (!HasOwnerAuthority() || O2CapacityAmount < 0.0f)
	{
		return false;
	}
	const float NewOxygenCapacity = OxygenCapacity + O2CapacityAmount;
	return SetOxygenCapacity(NewOxygenCapacity);
}

bool UAtlantisOxygenComponent::RequestDecreaseOxygenCapacity(const float O2CapacityAmount)
{
	if (!HasOwnerAuthority() || O2CapacityAmount < 0.0f)
	{
		return false;
	}
	const float NewOxygenCapacity = OxygenCapacity - O2CapacityAmount;
	bool bStatus = SetOxygenCapacity(NewOxygenCapacity); // capturing status here so that we can then check to reduce the current O2 before exiting.
	if (NewOxygenCapacity < CurrentOxygen)
	{
		const float O2Delta = CurrentOxygen - NewOxygenCapacity;
		TGuardValue<bool> SuppressAnalytics(bSuppressRequestAnalytics, true);
		RequestOxygen(O2Delta); // utilize this function to perform the decrease and notify the listeners
	}

	return bStatus;
}

void UAtlantisOxygenComponent::SetAllocatedOxygen(const float NewAllocatedOxygen)
{
	if (!HasOwnerAuthority() || FMath::IsNearlyEqual(AllocatedOxygen, NewAllocatedOxygen))
	{
		return;
	}

	const float OldAllocatedOxygen = AllocatedOxygen;
	AllocatedOxygen = NewAllocatedOxygen;

	OnRep_AllocatedOxygen(OldAllocatedOxygen);
	UpdateOxygenThresholds();
}

bool UAtlantisOxygenComponent::SetCurrentOxygen(const float NewCurrentOxygen)
{
	bool status = false;
	// Current oxygen includes the ballast allocation; consumption can only use the unlocked portion and cannot exceed capacity.
	const float ClampedOxygen = FMath::Clamp(NewCurrentOxygen, AllocatedOxygen, OxygenCapacity);
	if (!HasOwnerAuthority() || FMath::IsNearlyEqual(CurrentOxygen, ClampedOxygen))
	{
		status = false;
	}
	else
	{
		const float OldCurrentOxygen = CurrentOxygen;
		CurrentOxygen = ClampedOxygen;
		RecordOxygenDelta(OldCurrentOxygen, ClampedOxygen);
		OnRep_CurrentOxygen(OldCurrentOxygen);
		UpdateOxygenThresholds();
		status = true;
	}
	return status;
}

void UAtlantisOxygenComponent::SetCriticalOxygen(bool bNewCriticalOxygen)
{
	if (!HasOwnerAuthority() || bCriticalOxygen == bNewCriticalOxygen)
	{
		return;
	}

	bCriticalOxygen = bNewCriticalOxygen;
	if (UGameplayAnalyticsSubsystem* Analytics = GetAnalytics())
	{
		Analytics->RecordEvent(bNewCriticalOxygen
			? TEXT("Oxygen:CriticalEntered") : TEXT("Oxygen:CriticalRecovered"));
	}
	OnRep_CriticalOxygen();
}

void UAtlantisOxygenComponent::SetConsumingOxygen(bool bNewConsumingOxygen)
{


	if (!HasOwnerAuthority() || !GetWorld() || IsConsumingOxygen() == bNewConsumingOxygen)
	{
		return;
	}
	
	if (bNewConsumingOxygen)
	{
		StartOxygenConsumption();
	}
	else
	{
		StartOxygenRefill();
	}
}

void UAtlantisOxygenComponent::StartOxygenConsumption()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.ClearTimer(OxygenRefillTimerHandle);
	TimerManager.SetTimer(OxygenConsumptionTimerHandle, this, &UAtlantisOxygenComponent::ConsumeOxygen, OxygenConsumptionInterval, true);
}

bool UAtlantisOxygenComponent::IsConsumingOxygen() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimerManager().IsTimerActive(OxygenConsumptionTimerHandle);
}

void UAtlantisOxygenComponent::RefillOxygen()
{
	RestoreOxygen(OxygenRefillRate * OxygenConsumptionInterval, false);
}

void UAtlantisOxygenComponent::StartOxygenRefill()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.ClearTimer(OxygenConsumptionTimerHandle);
	TimerManager.SetTimer(OxygenRefillTimerHandle, this, &UAtlantisOxygenComponent::RefillOxygen,
						  OxygenConsumptionInterval, true);
}

void UAtlantisOxygenComponent::ConsumeOxygen()
{
	const float AvailableOxygen = GetAvailableOxygen();

	if (AvailableOxygen <= UE_KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float ConsumedOxygen = OxygenConsumptionRate * OxygenConsumptionInterval;
	RequestOxygen(FMath::Min(AvailableOxygen, ConsumedOxygen));
}

void UAtlantisOxygenComponent::OnRep_OxygenCapacity(const float OldOxygenCapacity) const
{
	OnOxygenCapacityChanged.Broadcast(OldOxygenCapacity, OxygenCapacity);
}

void UAtlantisOxygenComponent::OnRep_AllocatedOxygen(const float OldAllocatedOxygen) const
{
	OnAllocatedOxygenChanged.Broadcast(OldAllocatedOxygen, AllocatedOxygen);
}

void UAtlantisOxygenComponent::OnRep_CurrentOxygen(const float OldCurrentOxygen) const
{
	OnCurrentOxygenChanged.Broadcast(OldCurrentOxygen, CurrentOxygen);
}

void UAtlantisOxygenComponent::OnRep_CriticalOxygen() const
{
	OnCriticalOxygenChanged.Broadcast(bCriticalOxygen);
}

void UAtlantisOxygenComponent::UpdateOxygenThresholds()
{
	const float AvailableOxygen = CurrentOxygen - AllocatedOxygen;
	if (!bCriticalOxygen && AvailableOxygen <= CriticalOxygenThreshold)
	{
		SetCriticalOxygen(true);
	}
	else if (bCriticalOxygen && AvailableOxygen > CriticalOxygenThreshold + CriticalOxygenRecoveryMargin)
	{
		SetCriticalOxygen(false);
	}
}

bool UAtlantisOxygenComponent::RequestOxygen(const float RequestedOxygen)
{
	if (!HasOwnerAuthority() || RequestedOxygen < 0.f)
	{
		return false;
	}
	const bool bRequestAccepted = GetAvailableOxygen() >= RequestedOxygen;

	if (bRequestAccepted)
	{
		SetCurrentOxygen(CurrentOxygen - RequestedOxygen);
	}
	else
	{
		RecordFailedOxygenRequest(RequestedOxygen, GetAvailableOxygen(), false, true);
	}

	return bRequestAccepted;
}

bool UAtlantisOxygenComponent::RestoreOxygen(const float RestoreOxygenAmount, const bool bRestoreFullFlag)
{
	// This acts as the mirror opposite of RequestOxygen: where RequestOxygen subtracts, this adds
	bool status = false;
	if (!HasOwnerAuthority() || RestoreOxygenAmount < 0.0f)
	{
		status = false;
	}
	else
	{
		// if flag then restore to full regardless of restore oxygen amount param
		const float NewO2 = bRestoreFullFlag ? OxygenCapacity : CurrentOxygen + RestoreOxygenAmount;
		status = SetCurrentOxygen(NewO2);
	}

	return status;
}

bool UAtlantisOxygenComponent::RequestOxygenAllocation(const float RequestedOxygen)
{
	if (!HasOwnerAuthority() || RequestedOxygen < 0.f)
	{
		return false;
	}
	const bool bRequestAccepted = GetAvailableOxygen() >= RequestedOxygen;

	if (bRequestAccepted)
	{
		SetAllocatedOxygen(AllocatedOxygen + RequestedOxygen);
	}
	else
	{
		RecordFailedOxygenRequest(RequestedOxygen, GetAvailableOxygen(), false, true);
	}

	return bRequestAccepted;
}

bool UAtlantisOxygenComponent::ReleaseOxygen(const float ReleasedOxygen)
{
	if (!HasOwnerAuthority() || ReleasedOxygen < 0.f)
	{
		return false;
	}
	const bool bRequestAccepted = AllocatedOxygen >= ReleasedOxygen;

	if (bRequestAccepted)
	{
		SetAllocatedOxygen(AllocatedOxygen - ReleasedOxygen);
	}

	return bRequestAccepted;
}

bool UAtlantisOxygenComponent::ReallocateOxygen(float NewRequestedOxygen)
{
	return ReallocateOxygenInternal(NewRequestedOxygen, false);
}

bool UAtlantisOxygenComponent::ReallocateOxygenForBallast(float NewRequestedOxygen)
{
	return ReallocateOxygenInternal(NewRequestedOxygen, true);
}

bool UAtlantisOxygenComponent::ReallocateOxygenInternal(float NewRequestedOxygen, bool bBallast)
{
	if (!HasOwnerAuthority() || NewRequestedOxygen < 0.f || NewRequestedOxygen > CurrentOxygen)
	{
		if (HasOwnerAuthority() && NewRequestedOxygen > CurrentOxygen && NewRequestedOxygen >= 0.f)
		{
			RecordFailedOxygenRequest(NewRequestedOxygen, CurrentOxygen, bBallast, true);
		}
		return false;
	}

	SetAllocatedOxygen(NewRequestedOxygen);
	return true;
}

bool UAtlantisOxygenComponent::HasOwnerAuthority() const
{
	return GetOwnerRole() == ROLE_Authority;
}

UGameplayAnalyticsSubsystem* UAtlantisOxygenComponent::GetAnalytics() const
{
	if (!HasOwnerAuthority())
	{
		return nullptr;
	}
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			return GameInstance->GetSubsystem<UGameplayAnalyticsSubsystem>();
		}
	}
	return nullptr;
}

void UAtlantisOxygenComponent::RecordOxygenDelta(float OldOxygen, float NewOxygen) const
{
	if (bSuppressRequestAnalytics)
	{
		return;
	}
	if (UGameplayAnalyticsSubsystem* Analytics = GetAnalytics())
	{
		if (NewOxygen < OldOxygen)
		{
			Analytics->RecordValue(TEXT("Oxygen:Consumed"), OldOxygen - NewOxygen);
		}
		else if (NewOxygen > OldOxygen)
		{
			Analytics->RecordValue(TEXT("Oxygen:Recovered"), NewOxygen - OldOxygen);
		}
	}
}

void UAtlantisOxygenComponent::RecordFailedOxygenRequest(
	float Requested, float Available, bool bBallast, bool bInsufficient) const
{
	if (bSuppressRequestAnalytics)
	{
		return;
	}
	if (UGameplayAnalyticsSubsystem* Analytics = GetAnalytics())
	{
		Analytics->RecordEvent(TEXT("Oxygen:RequestFailed"));
		Analytics->RecordValue(TEXT("Oxygen:RequestedAmountFailed"), Requested);
		if (bInsufficient)
		{
			Analytics->RecordValue(TEXT("Oxygen:RequestShortfall"), FMath::Max(Requested - Available, 0.f));
		}
		if (bBallast)
		{
			Analytics->RecordEvent(TEXT("Oxygen:RequestFailedBallast"));
		}
	}
}

void UAtlantisOxygenComponent::RecordRejectedBallastAllocation(float RequestedOxygen)
{
	if (HasOwnerAuthority() && RequestedOxygen >= 0.f)
	{
		RecordFailedOxygenRequest(RequestedOxygen, CurrentOxygen, true, RequestedOxygen > CurrentOxygen);
	}
}

void UAtlantisOxygenComponent::OnActiveAnalyticsTick(UWorld* World, double ActiveSeconds)
{
	if (World == GetWorld() && HasOwnerAuthority() && bCriticalOxygen &&
		ActiveSeconds > 0.0 && FMath::IsFinite(ActiveSeconds))
	{
		if (UGameplayAnalyticsSubsystem* Analytics = GameplayAnalytics.Get())
		{
			Analytics->RecordValue(TEXT("Oxygen:CriticalDuration"), static_cast<float>(ActiveSeconds));
		}
	}
}
