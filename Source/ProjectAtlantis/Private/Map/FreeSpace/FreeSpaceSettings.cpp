// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/FreeSpaceSettings.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

// Queries

bool FFreeSpaceSettings::IsSolidClass(const UPrimitiveComponent& Component) const
{
	return SolidComponentClasses.ContainsByPredicate([&Component](const TSubclassOf<UPrimitiveComponent>& Class)
	{
		return Class && Component.IsA(Class);
	});
}

bool FFreeSpaceSettings::IsPassThrough(const AActor& Actor) const
{
	const bool bTagged = !PassThroughActorTag.IsNone() && Actor.ActorHasTag(PassThroughActorTag);
	return bTagged || PassThroughActorClasses.ContainsByPredicate([&Actor](const TSubclassOf<AActor>& Class)
	{
		return Class && Actor.IsA(Class);
	});
}
