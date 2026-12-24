// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "DynamicMesh/DynamicMesh3.h"

class ADynamicMeshActor;
class UWorld;

/// Debug view of the map's surface, shown in the normal game view
struct FMapSurfaceDebug
{
	// Debug

	/// True when Atlantis.Map.DrawSurface is on
	static bool IsEnabled();

	/// Shows the surface in the world, spawning the debug actor the first time
	///
	/// @param World World to show it in
	/// @param Surface Map surface, in world space
	/// @param bSurfaceChanged The surface was rebuilt since it was last shown
	/// @param InOutActor Debug actor showing the surface, spawned when empty
	static void Show(
		UWorld& World,
		const UE::Geometry::FDynamicMesh3& Surface,
		bool bSurfaceChanged,
		TObjectPtr<ADynamicMeshActor>& InOutActor
	);

	/// Removes the debug actor
	///
	/// @param InOutActor Debug actor to destroy, emptied
	static void Hide(TObjectPtr<ADynamicMeshActor>& InOutActor);
};
