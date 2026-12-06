// Copyright (c) 2026 ASGC

#include "AI/Detection/AtlantisConcealmentComponent.h"

#include "GameFramework/Character.h"

bool UAtlantisConcealmentComponent::Conceals(const AActor* Target) const
{
	if (Target == nullptr)
	{
		return false;
	}
	if (!bRequiresCrouch)
	{
		return true;
	}
	const ACharacter* Character = Cast<ACharacter>(Target);
	return Character != nullptr && Character->bIsCrouched;
}
