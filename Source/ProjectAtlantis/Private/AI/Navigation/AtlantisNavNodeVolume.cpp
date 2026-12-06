// Copyright (c) 2026 ASGC

#include "AI/Navigation/AtlantisNavNodeVolume.h"

#include "AI/AtlantisAITypes.h"
#include "AI/Navigation/AtlantisNavGraphSettings.h"
#include "AI/Navigation/AtlantisNavNode.h"
#include "Components/BrushComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/DefaultPhysicsVolume.h"
#include "GameFramework/PhysicsVolume.h"

AAtlantisNavNodeVolume::AAtlantisNavNodeVolume()
{
	bIsEditorOnlyActor = true;
	NodeClass = AAtlantisNavNode::StaticClass();

	// Pure authoring helper: must not block anything, including its own placement checks.
	if (UBrushComponent* BrushComp = GetBrushComponent())
	{
		BrushComp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	}
}

#if WITH_EDITOR

void AAtlantisNavNodeVolume::GenerateNodes()
{
	UWorld* World = GetWorld();
	if (World == nullptr || GetBrushComponent() == nullptr)
	{
		return;
	}
	if (NodeSpacing <= 0.f)
	{
		UE_LOG(LogAtlantisAI, Error, TEXT("[%hs] %s: set Node Spacing before generating nodes."), __FUNCTION__, *GetActorNameOrLabel());
		return;
	}
	if (NodeClass == nullptr)
	{
		UE_LOG(LogAtlantisAI, Error, TEXT("[%hs] %s: Node Class is empty."), __FUNCTION__, *GetActorNameOrLabel());
		return;
	}

	const UAtlantisNavGraphSettings* Settings = GetDefault<UAtlantisNavGraphSettings>();
	if (NodeSpacing >= Settings->MaxLinkDistance)
	{
		UE_LOG(LogAtlantisAI, Warning, TEXT("[%hs] %s: Node Spacing (%.0f) is not below the nav graph's Max Link Distance (%.0f); neighbouring nodes won't link."),
			__FUNCTION__, *GetActorNameOrLabel(), NodeSpacing, Settings->MaxLinkDistance);
	}

	if (GEngine != nullptr)
	{
		GEngine->BeginTransaction(TEXT("AtlantisNavNodeVolume"), NSLOCTEXT("AtlantisNavNodeVolume", "GenerateNodes", "Generate Nav Nodes"), this);
	}
	Modify();
	DestroyGeneratedNodes();

	// Same capsule and responses as the nav graph's link sweeps, so a spawned node is never "inside geometry".
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Settings->AgentRadius, Settings->AgentHalfHeight);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AtlantisNavNodeVolume), false, this);
	FCollisionResponseParams ResponseParams;
	ResponseParams.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	// Centre the grid inside the brush bounds so the margin is even on every side.
	const FBox Bounds = GetBrushComponent()->Bounds.GetBox();
	const FVector Size = Bounds.GetSize();
	const FIntVector Counts(
		FMath::FloorToInt(Size.X / NodeSpacing) + 1,
		FMath::FloorToInt(Size.Y / NodeSpacing) + 1,
		FMath::FloorToInt(Size.Z / NodeSpacing) + 1);
	const FVector Start = Bounds.GetCenter() - FVector(Counts - FIntVector(1)) * NodeSpacing * 0.5;

	const FString Folder = FString::Printf(TEXT("NavNodes/%s"), *GetActorNameOrLabel());
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	int32 NumBlocked = 0;
	int32 NumDry = 0;
	for (int32 X = 0; X < Counts.X; ++X)
	{
		for (int32 Y = 0; Y < Counts.Y; ++Y)
		{
			for (int32 Z = 0; Z < Counts.Z; ++Z)
			{
				const FVector Point = Start + FVector(X, Y, Z) * NodeSpacing;
				if (!EncompassesPoint(Point))
				{
					continue;
				}
				if (bOnlyInsideWater && !IsPointInWater(Point))
				{
					++NumDry;
					continue;
				}
				if (World->OverlapBlockingTestByChannel(Point, FQuat::Identity, ECC_Pawn, Capsule, QueryParams, ResponseParams))
				{
					++NumBlocked;
					continue;
				}

				AAtlantisNavNode* Node = World->SpawnActor<AAtlantisNavNode>(NodeClass, Point, FRotator::ZeroRotator, SpawnParams);
				if (Node == nullptr)
				{
					continue;
				}
				Node->SetActorLabel(FString::Printf(TEXT("%s_Node_%d"), *GetActorNameOrLabel(), GeneratedNodes.Num()));
				Node->SetFolderPath(*Folder);
				GeneratedNodes.Add(Node);
			}
		}
	}

	if (GEngine != nullptr)
	{
		GEngine->EndTransaction();
	}

	UE_LOG(LogAtlantisAI, Log, TEXT("[%hs] %s: spawned %d nav node(s); skipped %d blocked by geometry, %d out of water."),
		__FUNCTION__, *GetActorNameOrLabel(), GeneratedNodes.Num(), NumBlocked, NumDry);
}

void AAtlantisNavNodeVolume::ClearNodes()
{
	if (GEngine != nullptr)
	{
		GEngine->BeginTransaction(TEXT("AtlantisNavNodeVolume"), NSLOCTEXT("AtlantisNavNodeVolume", "ClearNodes", "Clear Nav Nodes"), this);
	}
	Modify();
	DestroyGeneratedNodes();
	if (GEngine != nullptr)
	{
		GEngine->EndTransaction();
	}
}

void AAtlantisNavNodeVolume::DestroyGeneratedNodes()
{
	for (const TSoftObjectPtr<AAtlantisNavNode>& NodePtr : GeneratedNodes)
	{
		if (AAtlantisNavNode* Node = NodePtr.Get())
		{
			Node->Modify();
			Node->Destroy();
		}
	}
	GeneratedNodes.Reset();
}

bool AAtlantisNavNodeVolume::IsPointInWater(const FVector& Point) const
{
	// Mirrors UAtlantisNavGraphSubsystem::IsInWater: no water volumes in the level means everything counts as water.
	bool bLevelHasWater = false;
	for (TActorIterator<APhysicsVolume> It(GetWorld()); It; ++It)
	{
		if (!It->bWaterVolume || It->IsA<ADefaultPhysicsVolume>())
		{
			continue;
		}
		bLevelHasWater = true;
		if (It->EncompassesPoint(Point))
		{
			return true;
		}
	}
	return !bLevelHasWater;
}

#endif
