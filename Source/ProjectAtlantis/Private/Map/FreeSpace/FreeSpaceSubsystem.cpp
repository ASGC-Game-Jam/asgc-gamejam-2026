// Copyright (c) 2026 ASGC

#include "Map/FreeSpace/FreeSpaceSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/DefaultPhysicsVolume.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogFreeSpace, Log, All);

namespace FreeSpace
{
	/// Shrinks each probe box so geometry that only touches a cube's face doesn't fill it
	constexpr float ProbeInset = 1.f;

	/// The six face neighbours of a cube
	const FIntVector NeighbourOffsets[] = {
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1)
	};

	/// Straight down
	const FIntVector Down(0, 0, -1);

	/// Debug boxes are drawn at this fraction of a cube so neighbours stay apart
	constexpr float DebugBoxScale = 0.45f;

	/// 0 off, 1 free cubes, 2 free cubes plus walls, out-of-reach air and space outside the level
	TAutoConsoleVariable<int32> CVarDrawFreeSpace(
		TEXT("Atlantis.Map.DrawFreeSpace"),
		0,
		TEXT("Draws the map's free-space grid around the player. 0 off, 1 free cubes (blue water, green air), 2 also walls (grey), out-of-reach air (orange) and space outside the level (magenta)"),
		ECVF_Cheat);
}

// Lifecycle

void UFreeSpaceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UFreeSpaceSubsystem::HandleLevelAdded);
}

void UFreeSpaceSubsystem::Deinitialize()
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	Super::Deinitialize();
}

bool UFreeSpaceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UFreeSpaceSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bHasGrid)
	{
		return;
	}

	// Newly streamed levels can bring water and let the waiting frontier continue

	if (bLevelsChanged)
	{
		bLevelsChanged = false;
		UnloadedChunks.Reset();
		GatherWaterVolumes();
		Queue.Append(Waiting);
		Waiting.Reset();
	}

	// Fill a little each frame, then report once it runs dry

	if (!IsBuildComplete())
	{
		StepFill(Settings.FrameBudgetMs / 1000.0);
		++FillFrames;
	}
	else if (!bStatsLogged)
	{
		LogBuildStats();
	}

	DrawDebug();
}

TStatId UFreeSpaceSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFreeSpaceSubsystem, STATGROUP_Tickables);
}

// Build

bool UFreeSpaceSubsystem::RequestBuild(
	const FFreeSpaceSettings& InSettings,
	const APawn& Seeker)
{
	const FVector SeekerLocation = Seeker.GetActorLocation();

	// A grid already exists: only make sure the seeker's spot is part of it

	if (bHasGrid)
	{
		AddSeed(SeekerLocation);
		return true;
	}

	if (!InSettings.IsValid())
	{
		UE_LOG(LogFreeSpace, Warning,
			TEXT("Free space can't be built: Cube Size, Max Cells, Frame Budget and Solid Component Classes must be set"));
		return false;
	}

	// Solid means "blocks the seeker", so the seeker's collision type is the probe channel

	Settings = InSettings;
	if (const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Seeker.GetRootComponent()))
	{
		ProbeChannel = Root->GetCollisionObjectType();
	}

	// Fresh grid aligned to the world origin

	Grid.Reset(FVector::ZeroVector, Settings.CubeSize);
	Queue.Reset();
	QueueHead = 0;
	Waiting.Reset();
	ProbeResults.Reset();
	LoadedChunks.Reset();
	UnloadedChunks.Reset();
	ProbeCount = 0;
	ProbeSeconds = 0.0;
	FillSeconds = 0.0;
	FillFrames = 0;
	SafetyBoxHits = 0;

	if (!BuildSafetyBox())
	{
		return false;
	}

	GatherWaterVolumes();
	bHasGrid = true;
	AddSeed(SeekerLocation);
	return true;
}

void UFreeSpaceSubsystem::AddSeed(const FVector& WorldLocation)
{
	if (!bHasGrid)
	{
		return;
	}

	// Nothing to do when the spot is already known free space

	const FIntVector Start = Grid.WorldToCell(WorldLocation);
	if (Grid.IsFree(Start))
	{
		return;
	}

	// The seeker's own cube can be blocked by nearby rock, so try its neighbours too, closest first

	TArray<FIntVector> Candidates;
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			for (int32 Z = -1; Z <= 1; ++Z)
			{
				Candidates.Add(Start + FIntVector(X, Y, Z));
			}
		}
	}
	Candidates.Sort([&Start](const FIntVector& A, const FIntVector& B)
	{
		return (A - Start).Size() < (B - Start).Size();
	});

	for (const FIntVector& Cell : Candidates)
	{
		const EFreeSpaceCell State = Grid.GetCell(Cell);
		if (State == EFreeSpaceCell::FreeAir || State == EFreeSpaceCell::FreeWater)
		{
			return;
		}

		if (State == EFreeSpaceCell::Wall || !IsInsideSafetyBox(Cell) || !IsLoaded(Cell) || IsBlocked(Cell))
		{
			continue;
		}

		Seed(Cell, IsInWater(Grid.CellToWorld(Cell)));
		return;
	}

	UE_LOG(LogFreeSpace, Warning, TEXT("No free cube near %s to start the free-space fill from"), *WorldLocation.ToString());
}

void UFreeSpaceSubsystem::FinishBuild()
{
	if (bHasGrid && !IsBuildComplete())
	{
		StepFill(-1.0);
		++FillFrames;
	}
}

// Fill

void UFreeSpaceSubsystem::StepFill(double BudgetSeconds)
{
	const double StartTime = FPlatformTime::Seconds();

	while (QueueHead < Queue.Num())
	{
		// Runaway guard

		if (Grid.GetClassifiedCount() >= Settings.MaxCells)
		{
			UE_LOG(LogFreeSpace, Warning, TEXT("Free-space fill stopped at Max Cells (%d)"), Settings.MaxCells);
			QueueHead = Queue.Num();
			break;
		}

		// Spread the oldest queued cube, so the fill grows outward from the seed

		const FQueuedCell From = Queue[QueueHead++];
		if (From.Spread == ESpread::DownOnly)
		{
			VisitNeighbour(From, FreeSpace::Down);
		}
		else
		{
			for (const FIntVector& Offset : FreeSpace::NeighbourOffsets)
			{
				VisitNeighbour(From, Offset);
			}
		}

		if (BudgetSeconds >= 0.0 && FPlatformTime::Seconds() - StartTime > BudgetSeconds)
		{
			break;
		}
	}

	// Drop processed entries so the queue doesn't grow forever

	if (QueueHead >= Queue.Num())
	{
		Queue.Reset();
		QueueHead = 0;
	}
	else if (QueueHead > Queue.Num() / 2)
	{
		Queue.RemoveAt(0, QueueHead, EAllowShrinking::No);
		QueueHead = 0;
	}

	FillSeconds += FPlatformTime::Seconds() - StartTime;
	bStatsLogged = false;
}

void UFreeSpaceSubsystem::VisitNeighbour(
	const FQueuedCell& From,
	const FIntVector& Offset)
{
	const FIntVector Cell = From.Cell + Offset;

	// Classified cubes are final, only waiting ones get another look

	const EFreeSpaceCell State = Grid.GetCell(Cell);
	if (State != EFreeSpaceCell::Unknown && State != EFreeSpaceCell::NotLoaded)
	{
		return;
	}

	// Stop rule 1: never leave the level

	if (!IsInsideSafetyBox(Cell))
	{
		++SafetyBoxHits;
		return;
	}

	// Space that hasn't streamed in waits; the cube spreads again when something loads

	if (!IsLoaded(Cell))
	{
		Grid.SetCell(Cell, EFreeSpaceCell::NotLoaded);
		Waiting.Add(From);
		return;
	}

	if (IsBlocked(Cell))
	{
		Grid.SetCell(Cell, EFreeSpaceCell::Wall);
		return;
	}

	// Empty space with nothing below it is open space around the level, never part of it

	if (!HasFloorBelow(Cell))
	{
		Grid.SetCell(Cell, EFreeSpaceCell::Outside);
		return;
	}

	// Stop rule 2: water is reachable everywhere

	if (IsInWater(Grid.CellToWorld(Cell)))
	{
		Grid.SetCell(Cell, EFreeSpaceCell::FreeWater);
		Queue.Add({ Cell, ESpread::All });
		return;
	}

	// Stop rule 3: air counts only close above ground or a water surface

	const float SupportHeight = MeasureSupportHeight(Cell);
	const bool bReachable = SupportHeight <= Settings.ClimbHeight;
	const bool bShown = bReachable || SupportHeight <= Settings.ShownAirHeight;
	Grid.SetCell(Cell, bShown ? EFreeSpaceCell::FreeAir : EFreeSpaceCell::OutOfReach);

	if (bReachable)
	{
		Queue.Add({ Cell, ESpread::All });
	}
	else if (Offset.Z <= 0)
	{
		// Walking off a ledge or falling: keep dropping until something holds the player

		Queue.Add({ Cell, ESpread::DownOnly });
	}
}

void UFreeSpaceSubsystem::Seed(
	const FIntVector& Cell,
	bool bInWater)
{
	Grid.SetCell(Cell, bInWater ? EFreeSpaceCell::FreeWater : EFreeSpaceCell::FreeAir);
	Queue.Add({ Cell, ESpread::All });
	bStatsLogged = false;
}

float UFreeSpaceSubsystem::MeasureSupportHeight(const FIntVector& Cell)
{
	// Look down only as far as the reach settings care about

	const float ReachHeight = FMath::Max(Settings.ClimbHeight, Settings.ShownAirHeight);
	const int32 MaxSteps = FMath::CeilToInt(ReachHeight / Settings.CubeSize) + 1;

	for (int32 Step = 1; Step <= MaxSteps; ++Step)
	{
		const FIntVector Below = Cell - FIntVector(0, 0, Step);
		const EFreeSpaceCell Known = Grid.GetCell(Below);

		// Ground or a water surface holds the player

		const bool bSupport = Known == EFreeSpaceCell::Wall
			|| Known == EFreeSpaceCell::FreeWater
			|| (Known == EFreeSpaceCell::Unknown && IsLoaded(Below)
				&& (IsBlocked(Below) || IsInWater(Grid.CellToWorld(Below))));

		if (bSupport)
		{
			return (Step - 1) * Settings.CubeSize;
		}
	}

	return TNumericLimits<float>::Max();
}

// Probes

bool UFreeSpaceSubsystem::IsBlocked(const FIntVector& Cell)
{
	if (const bool* Known = ProbeResults.Find(Cell))
	{
		return *Known;
	}

	const double StartTime = FPlatformTime::Seconds();

	// Box the size of the cube on the seeker's channel; characters never count

	FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeSpaceProbe), false);
	FCollisionResponseParams Responses;
	Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	const FVector HalfExtent(Settings.CubeSize * 0.5f - FreeSpace::ProbeInset);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByChannel(Overlaps, Grid.CellToWorld(Cell), FQuat::Identity, ProbeChannel,
		FCollisionShape::MakeBox(HalfExtent), Params, Responses);

	// Only real level geometry counts, and pass-through actors such as doors never do

	const bool bBlocked = Overlaps.ContainsByPredicate([this](const FOverlapResult& Overlap)
	{
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		return Overlap.bBlockingHit && Component && IsSolid(*Component);
	});

	ProbeResults.Add(Cell, bBlocked);
	++ProbeCount;
	ProbeSeconds += FPlatformTime::Seconds() - StartTime;
	return bBlocked;
}

bool UFreeSpaceSubsystem::HasFloorBelow(const FIntVector& Cell) const
{
	// Straight down from the cube's centre to the bottom of the safety box

	const FVector Start = Grid.CellToWorld(Cell);
	const FVector End(Start.X, Start.Y, Grid.CellToWorld(SafetyMin).Z - Grid.GetCubeSize() * 0.5f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeSpaceFloor), false);
	FCollisionResponseParams Responses;
	Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);

	// Blockers that aren't level geometry are skipped and the trace runs again past them

	FHitResult Hit;
	while (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ProbeChannel, Params, Responses))
	{
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (!Component || IsSolid(*Component))
		{
			return true;
		}
		Params.AddIgnoredComponent(Component);
	}

	return false;
}

bool UFreeSpaceSubsystem::IsSolid(const UPrimitiveComponent& Component) const
{
	const bool bSolidClass = Settings.SolidComponentClasses.ContainsByPredicate(
		[&Component](const TSubclassOf<UPrimitiveComponent>& Class) { return Class && Component.IsA(Class); });
	if (!bSolidClass)
	{
		return false;
	}

	const AActor* Owner = Component.GetOwner();
	const bool bPassThrough = Owner
		&& ((!Settings.PassThroughActorTag.IsNone() && Owner->ActorHasTag(Settings.PassThroughActorTag))
			|| Settings.PassThroughActorClasses.ContainsByPredicate(
				[Owner](const TSubclassOf<AActor>& Class) { return Class && Owner->IsA(Class); }));
	return !bPassThrough;
}

bool UFreeSpaceSubsystem::IsInWater(const FVector& WorldLocation) const
{
	return WaterVolumes.ContainsByPredicate([&WorldLocation](const TWeakObjectPtr<APhysicsVolume>& Volume)
	{
		return Volume.IsValid() && Volume->EncompassesPoint(WorldLocation);
	});
}

bool UFreeSpaceSubsystem::IsLoaded(const FIntVector& Cell)
{
	// Without streaming everything is always loaded

	const UWorld* World = GetWorld();
	const UWorldPartition* Partition = World ? World->GetWorldPartition() : nullptr;
	const UWorldPartitionSubsystem* PartitionSubsystem = World ? World->GetSubsystem<UWorldPartitionSubsystem>() : nullptr;
	if (!Partition || !Partition->IsStreamingEnabled() || !PartitionSubsystem)
	{
		return true;
	}

	// Answers are kept per chunk until something streams in

	const FIntVector Chunk = FFreeSpaceGrid::CellToChunk(Cell);
	if (LoadedChunks.Contains(Chunk))
	{
		return true;
	}
	if (UnloadedChunks.Contains(Chunk))
	{
		return false;
	}

	// Ask streaming whether every cell around the chunk is active

	FWorldPartitionStreamingQuerySource Query(Grid.ChunkToWorld(Chunk));
	Query.Radius = Grid.GetCubeSize() * FFreeSpaceGrid::ChunkSize * UE_HALF_SQRT_3;
	Query.bUseGridLoadingRange = false;

	const bool bLoaded = PartitionSubsystem->IsStreamingCompleted(EWorldPartitionRuntimeCellState::Activated, { Query }, false);
	(bLoaded ? LoadedChunks : UnloadedChunks).Add(Chunk);
	return bLoaded;
}

bool UFreeSpaceSubsystem::IsInsideSafetyBox(const FIntVector& Cell) const
{
	return Cell.X >= SafetyMin.X && Cell.Y >= SafetyMin.Y && Cell.Z >= SafetyMin.Z
		&& Cell.X <= SafetyMax.X && Cell.Y <= SafetyMax.Y && Cell.Z <= SafetyMax.Z;
}

// Setup

bool UFreeSpaceSubsystem::BuildSafetyBox()
{
	UWorld* World = GetWorld();
	FBox Bounds(ForceInit);

	// Streamed worlds know their full bounds even before every cell has loaded

	if (const UWorldPartition* Partition = World->GetWorldPartition(); Partition && Partition->IsStreamingEnabled())
	{
		Bounds = Partition->GetRuntimeWorldBounds();
	}

	// Otherwise measure every solid that blocks the seeker

	if (!Bounds.IsValid)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			It->ForEachComponent<UPrimitiveComponent>(false, [this, &Bounds](const UPrimitiveComponent* Component)
			{
				const bool bSolidClass = Settings.SolidComponentClasses.ContainsByPredicate(
					[Component](const TSubclassOf<UPrimitiveComponent>& Class) { return Class && Component->IsA(Class); });
				if (bSolidClass && Component->IsQueryCollisionEnabled()
					&& Component->GetCollisionResponseToChannel(ProbeChannel) == ECR_Block)
				{
					Bounds += Component->Bounds.GetBox();
				}
			});
		}
	}

	if (!Bounds.IsValid)
	{
		UE_LOG(LogFreeSpace, Warning, TEXT("Free space can't be built: no solid geometry found to bound the level"));
		return false;
	}

	const FVector Margin(Settings.SafetyMarginCubes * Settings.CubeSize);
	SafetyMin = Grid.WorldToCell(Bounds.Min - Margin);
	SafetyMax = Grid.WorldToCell(Bounds.Max + Margin);
	UE_LOG(LogFreeSpace, Log, TEXT("Free-space safety box %s, %s cubes"),
		*Bounds.ToString(), *(SafetyMax - SafetyMin + FIntVector(1)).ToString());
	return true;
}

void UFreeSpaceSubsystem::GatherWaterVolumes()
{
	WaterVolumes.Reset();
	for (TActorIterator<APhysicsVolume> It(GetWorld()); It; ++It)
	{
		if (It->bWaterVolume && !It->IsA<ADefaultPhysicsVolume>())
		{
			WaterVolumes.Add(*It);
		}
	}
}

void UFreeSpaceSubsystem::HandleLevelAdded(
	ULevel* Level,
	UWorld* World)
{
	if (World == GetWorld())
	{
		bLevelsChanged = true;
	}
}

// Debug

void UFreeSpaceSubsystem::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	const int32 Mode = FreeSpace::CVarDrawFreeSpace.GetValueOnGameThread();
	UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (Mode <= 0 || !Pawn)
	{
		return;
	}

	// Safety box

	const FVector Half(Grid.GetCubeSize() * 0.5f);
	const FBox SafetyBox(Grid.CellToWorld(SafetyMin) - Half, Grid.CellToWorld(SafetyMax) + Half);
	DrawDebugBox(World, SafetyBox.GetCenter(), SafetyBox.GetExtent(), FColor::White);

	// Cubes around the player, read straight from the grid

	const FIntVector Centre = Grid.WorldToCell(Pawn->GetActorLocation());
	const int32 Reach = FMath::CeilToInt(Settings.DebugDrawRadius / Grid.GetCubeSize());
	const FVector BoxExtent(Grid.GetCubeSize() * FreeSpace::DebugBoxScale);

	for (int32 X = -Reach; X <= Reach; ++X)
	{
		for (int32 Y = -Reach; Y <= Reach; ++Y)
		{
			for (int32 Z = -Reach; Z <= Reach; ++Z)
			{
				const FIntVector Cell = Centre + FIntVector(X, Y, Z);
				const EFreeSpaceCell State = Grid.GetCell(Cell);
				const bool bFree = State == EFreeSpaceCell::FreeWater || State == EFreeSpaceCell::FreeAir;
				if (State == EFreeSpaceCell::Unknown || (!bFree && Mode < 2))
				{
					continue;
				}

				FColor Colour = FColor::Red;
				switch (State)
				{
				case EFreeSpaceCell::FreeWater: Colour = FColor::Blue; break;
				case EFreeSpaceCell::FreeAir: Colour = FColor::Green; break;
				case EFreeSpaceCell::Wall: Colour = FColor::Silver; break;
				case EFreeSpaceCell::OutOfReach: Colour = FColor::Orange; break;
				case EFreeSpaceCell::Outside: Colour = FColor::Magenta; break;
				default: break;
				}

				DrawDebugBox(World, Grid.CellToWorld(Cell), BoxExtent, Colour);
			}
		}
	}
#endif
}

void UFreeSpaceSubsystem::LogBuildStats()
{
	bStatsLogged = true;

	// Count every state once

	int32 Counts[static_cast<int32>(EFreeSpaceCell::NotLoaded) + 1] = {};
	Grid.ForEachCell([&Counts](const FIntVector&, EFreeSpaceCell State)
	{
		++Counts[static_cast<int32>(State)];
	});

	UE_LOG(LogFreeSpace, Log,
		TEXT("Free space built: %d cubes (water %d, air %d, wall %d, out of reach %d, outside %d, not loaded %d) | %d probes, %.1f us/probe | fill %.1f ms over %d frames | safety box hits %d | waiting %d"),
		Grid.GetClassifiedCount(),
		Counts[static_cast<int32>(EFreeSpaceCell::FreeWater)],
		Counts[static_cast<int32>(EFreeSpaceCell::FreeAir)],
		Counts[static_cast<int32>(EFreeSpaceCell::Wall)],
		Counts[static_cast<int32>(EFreeSpaceCell::OutOfReach)],
		Counts[static_cast<int32>(EFreeSpaceCell::Outside)],
		Counts[static_cast<int32>(EFreeSpaceCell::NotLoaded)],
		ProbeCount,
		ProbeCount > 0 ? ProbeSeconds * 1e6 / ProbeCount : 0.0,
		FillSeconds * 1e3,
		FillFrames,
		SafetyBoxHits,
		Waiting.Num());
}
