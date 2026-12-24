// Copyright (c) 2026 ASGC

#include "Map/Debug/MapSurfaceDebug.h"

#include "Components/DynamicMeshComponent.h"
#include "DynamicMeshActor.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace MapSurfaceDebug
{
	/// 0 off, 1 lit surface, 2 vertex colours
	TAutoConsoleVariable<int32> CVarDrawSurface(
		TEXT("Atlantis.Map.DrawSurface"),
		0,
		TEXT("Shows the map's surface in the game view. 0 off, 1 lit with the default material (shape), 2 vertex colours (red = water, green = height)"),
		ECVF_Cheat);

	/// Debug mode that shows the vertex colours
	constexpr int32 VertexColourMode = 2;
}

// Debug

bool FMapSurfaceDebug::IsEnabled()
{
#if ENABLE_DRAW_DEBUG
	return MapSurfaceDebug::CVarDrawSurface.GetValueOnGameThread() > 0;
#else
	return false;
#endif
}

void FMapSurfaceDebug::Show(
	UWorld& World,
	const UE::Geometry::FDynamicMesh3& Surface,
	bool bSurfaceChanged,
	TObjectPtr<ADynamicMeshActor>& InOutActor)
{
#if ENABLE_DRAW_DEBUG
	// The actor only shows the mesh: no collision, no shadows

	const bool bSpawned = !InOutActor;
	if (bSpawned)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		InOutActor = World.SpawnActor<ADynamicMeshActor>(Params);
		if (!InOutActor)
		{
			return;
		}

		InOutActor->SetActorEnableCollision(false);
		InOutActor->GetDynamicMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		InOutActor->GetDynamicMeshComponent()->SetShadowsEnabled(false);
	}

	// Follow the debug mode and the latest surface

	UDynamicMeshComponent* Component = InOutActor->GetDynamicMeshComponent();
	const bool bVertexColours = MapSurfaceDebug::CVarDrawSurface.GetValueOnGameThread() >= MapSurfaceDebug::VertexColourMode;
	Component->SetColorOverrideMode(bVertexColours ? EDynamicMeshComponentColorOverrideMode::VertexColors : EDynamicMeshComponentColorOverrideMode::None);

	if (bSpawned || bSurfaceChanged)
	{
		UE::Geometry::FDynamicMesh3 Copy(Surface);
		Component->SetMesh(MoveTemp(Copy));
	}
#endif
}

void FMapSurfaceDebug::Hide(TObjectPtr<ADynamicMeshActor>& InOutActor)
{
	if (InOutActor)
	{
		InOutActor->Destroy();
	}
	InOutActor = nullptr;
}
