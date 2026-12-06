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
#include "Misc/MessageDialog.h"
#include "Misc/ScopedSlowTask.h"

#define LOCTEXT_NAMESPACE "AtlantisNavNodeVolume"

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

namespace
{
	/** Water physics volumes of the world, gathered once per generation (same rule as the nav graph subsystem). */
	TArray<const APhysicsVolume*> GatherWaterVolumes(UWorld* World)
	{
		TArray<const APhysicsVolume*> WaterVolumes;
		for (TActorIterator<APhysicsVolume> It(World); It; ++It)
		{
			if (It->bWaterVolume && !It->IsA<ADefaultPhysicsVolume>())
			{
				WaterVolumes.Add(*It);
			}
		}
		return WaterVolumes;
	}

	/** Mirrors UAtlantisNavGraphSubsystem::IsInWater: no water volumes in the level means everything counts as water. */
	bool IsInAnyWater(const TArray<const APhysicsVolume*>& WaterVolumes, const FVector& Point)
	{
		if (WaterVolumes.IsEmpty())
		{
			return true;
		}
		return WaterVolumes.ContainsByPredicate([&Point](const APhysicsVolume* Volume) { return Volume->EncompassesPoint(Point); });
	}

	FIntVector ComputeGridCounts(const FVector& Size, float Spacing)
	{
		// Clamped before the int conversion so a huge volume or tiny spacing can't overflow; validation rejects it anyway.
		auto Axis = [Spacing](double Length) { return static_cast<int32>(FMath::Min<double>(FMath::FloorToDouble(Length / Spacing) + 1.0, MAX_int32)); };
		return FIntVector(Axis(Size.X), Axis(Size.Y), Axis(Size.Z));
	}
}

bool AAtlantisNavNodeVolume::ValidateGeneration(const FIntVector& Counts) const
{
	const UAtlantisNavGraphSettings* Settings = GetDefault<UAtlantisNavGraphSettings>();
	const FText VolumeName = FText::FromString(GetActorNameOrLabel());

	auto Refuse = [this](const FText& Message)
	{
		UE_LOG(LogAtlantisAI, Error, TEXT("[%hs] %s"), __FUNCTION__, *Message.ToString());
		FMessageDialog::Open(EAppMsgType::Ok, Message, LOCTEXT("DialogTitle", "Atlantis Nav Node Volume"));
		return false;
	};

	if (NodeClass == nullptr)
	{
		return Refuse(FText::Format(LOCTEXT("NoNodeClass", "{0}: Node Class is empty."), VolumeName));
	}

	// Nodes closer together than one enemy width add nothing to the graph, only cost.
	const float MinSpacing = Settings->AgentRadius * 2.f;
	if (NodeSpacing < MinSpacing)
	{
		return Refuse(FText::Format(
			LOCTEXT("SpacingTooSmall", "{0}: Node Spacing ({1} cm) is below the enemy's width ({2} cm, 2 x Agent Radius in Project Settings > Atlantis AI Navigation). Increase Node Spacing."),
			VolumeName, FText::AsNumber(NodeSpacing), FText::AsNumber(MinSpacing)));
	}

	const int64 GridPoints = static_cast<int64>(Counts.X) * Counts.Y * Counts.Z;
	if (GridPoints > Settings->MaxNodesPerVolume)
	{
		return Refuse(FText::Format(
			LOCTEXT("TooManyNodes", "{0}: this spacing gives up to {1} grid points, over the limit of {2} (Max Nodes Per Volume in Project Settings > Atlantis AI Navigation). Increase Node Spacing or shrink the volume."),
			VolumeName, FText::AsNumber(GridPoints), FText::AsNumber(Settings->MaxNodesPerVolume)));
	}

	if (NodeSpacing >= Settings->MaxLinkDistance)
	{
		UE_LOG(LogAtlantisAI, Warning, TEXT("[%hs] %s: Node Spacing (%.0f) is not below the nav graph's Max Link Distance (%.0f); neighbouring nodes won't link."),
			__FUNCTION__, *GetActorNameOrLabel(), NodeSpacing, Settings->MaxLinkDistance);
	}
	return true;
}

void AAtlantisNavNodeVolume::GenerateNodes()
{
	UWorld* World = GetWorld();
	if (World == nullptr || GetBrushComponent() == nullptr)
	{
		return;
	}

	// Guard against zero/negative spacing before dividing by it; ValidateGeneration explains the real minimum.
	const float SafeSpacing = FMath::Max(NodeSpacing, UE_KINDA_SMALL_NUMBER);
	const FBox Bounds = GetBrushComponent()->Bounds.GetBox();
	const FIntVector Counts = ComputeGridCounts(Bounds.GetSize(), SafeSpacing);
	if (!ValidateGeneration(Counts))
	{
		return;
	}

	const UAtlantisNavGraphSettings* Settings = GetDefault<UAtlantisNavGraphSettings>();

	if (GEngine != nullptr)
	{
		GEngine->BeginTransaction(TEXT("AtlantisNavNodeVolume"), LOCTEXT("GenerateNodes", "Generate Nav Nodes"), this);
	}
	Modify();
	DestroyGeneratedNodes();

	// Same capsule and responses as the nav graph's link sweeps, so a spawned node is never "inside geometry".
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Settings->AgentRadius, Settings->AgentHalfHeight);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AtlantisNavNodeVolume), false, this);
	FCollisionResponseParams ResponseParams;
	ResponseParams.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	const TArray<const APhysicsVolume*> WaterVolumes = bOnlyInsideWater ? GatherWaterVolumes(World) : TArray<const APhysicsVolume*>();

	// Centre the grid inside the brush bounds so the margin is even on every side.
	const FVector Start = Bounds.GetCenter() - FVector(Counts - FIntVector(1)) * NodeSpacing * 0.5;

	const FString Folder = FString::Printf(TEXT("NavNodes/%s"), *GetActorNameOrLabel());
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	FScopedSlowTask SlowTask(static_cast<float>(Counts.X), LOCTEXT("GeneratingNodes", "Generating nav nodes..."));
	SlowTask.MakeDialog(/*bShowCancelButton*/ true);

	int32 NumBlocked = 0;
	int32 NumDry = 0;
	bool bCancelled = false;
	for (int32 X = 0; X < Counts.X && !bCancelled; ++X)
	{
		SlowTask.EnterProgressFrame(1.f);
		bCancelled = SlowTask.ShouldCancel();

		for (int32 Y = 0; Y < Counts.Y && !bCancelled; ++Y)
		{
			for (int32 Z = 0; Z < Counts.Z; ++Z)
			{
				const FVector Point = Start + FVector(X, Y, Z) * NodeSpacing;
				if (!EncompassesPoint(Point))
				{
					continue;
				}
				if (bOnlyInsideWater && !IsInAnyWater(WaterVolumes, Point))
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

	UE_LOG(LogAtlantisAI, Log, TEXT("[%hs] %s: %s %d nav node(s); skipped %d blocked by geometry, %d out of water."),
		__FUNCTION__, *GetActorNameOrLabel(), bCancelled ? TEXT("cancelled after spawning") : TEXT("spawned"), GeneratedNodes.Num(), NumBlocked, NumDry);
}

void AAtlantisNavNodeVolume::ClearNodes()
{
	if (GEngine != nullptr)
	{
		GEngine->BeginTransaction(TEXT("AtlantisNavNodeVolume"), LOCTEXT("ClearNodes", "Clear Nav Nodes"), this);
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

#endif

#undef LOCTEXT_NAMESPACE
