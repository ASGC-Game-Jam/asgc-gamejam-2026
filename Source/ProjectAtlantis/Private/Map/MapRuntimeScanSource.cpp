// Copyright (c) 2026 ASGC

#include "Map/MapRuntimeScanSource.h"

#include "Components/PrimitiveComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisMapScan, Log, All);

// Queries

void UAtlantisMapRuntimeScanSource::GatherPrimitives(
	const UWorld& World,
	const APawn& Viewer,
	TArray<UPrimitiveComponent*>& OutPrimitives) const
{
	OutPrimitives.Reset();

	// Solid means "blocks the player", so the viewer's own collision type is the test channel

	const UPrimitiveComponent* ViewerRoot = Cast<UPrimitiveComponent>(Viewer.GetRootComponent());
	if (!ViewerRoot)
	{
		UE_LOG(LogAtlantisMapScan, Warning,
			TEXT("%s has no primitive root component, the map can't tell what blocks it"), *Viewer.GetName());
		return;
	}

	if (IncludedComponentClasses.IsEmpty())
	{
		UE_LOG(LogAtlantisMapScan, Warning,
			TEXT("%s has no Included Component Classes, the map will be empty"), *GetPathName());
		return;
	}

	const ECollisionChannel ViewerChannel = ViewerRoot->GetCollisionObjectType();

	// Keep every primitive of every allowed actor that passes the filter

	for (TActorIterator<AActor> It(&World); It; ++It)
	{
		const AActor* Actor = *It;
		if (!Actor || !IsActorAllowed(*Actor, Viewer))
		{
			continue;
		}

		Actor->ForEachComponent<UPrimitiveComponent>(false,
			[this, ViewerChannel, &OutPrimitives](UPrimitiveComponent* Primitive)
			{
				if (Primitive && IsPrimitiveAllowed(*Primitive, ViewerChannel))
				{
					OutPrimitives.Add(Primitive);
				}
			});
	}

	UE_LOG(LogAtlantisMapScan, Verbose, TEXT("Map scan kept %d primitives"), OutPrimitives.Num());
}

// Filter

bool UAtlantisMapRuntimeScanSource::IsActorAllowed(
	const AActor& Actor,
	const APawn& Viewer) const
{
	// Characters move, so they are never part of the map geometry

	if (&Actor == &Viewer || Actor.IsA<APawn>() || Actor.GetAttachParentActor() == &Viewer)
	{
		return false;
	}

	if (Actor.IsHidden())
	{
		return false;
	}

	return HiddenActorTag.IsNone() || !Actor.ActorHasTag(HiddenActorTag);
}

bool UAtlantisMapRuntimeScanSource::IsPrimitiveAllowed(
	const UPrimitiveComponent& Primitive,
	ECollisionChannel ViewerChannel) const
{
	// Only component types the Blueprint asked for

	const bool bIncludedClass = IncludedComponentClasses.ContainsByPredicate(
		[&Primitive](const TSubclassOf<UPrimitiveComponent>& Class)
		{
			return Class && Primitive.IsA(Class);
		});

	if (!bIncludedClass || !Primitive.IsRegistered())
	{
		return false;
	}

	// Must be something the player can see

	if (!Primitive.IsVisible() || Primitive.bHiddenInGame)
	{
		return false;
	}

	// Must be something the player bumps into, which drops kelp, grass and triggers

	if (!Primitive.IsQueryCollisionEnabled()
		|| Primitive.GetCollisionResponseToChannel(ViewerChannel) != ECR_Block)
	{
		return false;
	}

	// Must be big enough to read on the map

	const float LongestSide = Primitive.Bounds.BoxExtent.GetMax() * 2.f;
	return LongestSide >= MinBoundsSize;
}
