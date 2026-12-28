// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"

/// Fixed offsets to the cubes around a free-space grid cube
namespace FreeSpaceNeighbours
{
	/// The six cubes sharing a face with a cube
	inline const FIntVector Faces[] = {
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1)
	};

	/// The cube itself and all 26 cubes touching it, closest first: itself, faces, edges, corners
	inline const FIntVector NearestFirst[] = {
		// Itself
		FIntVector(0, 0, 0),

		// Faces
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1),

		// Edges
		FIntVector(1, 1, 0), FIntVector(1, -1, 0), FIntVector(-1, 1, 0), FIntVector(-1, -1, 0),
		FIntVector(1, 0, 1), FIntVector(1, 0, -1), FIntVector(-1, 0, 1), FIntVector(-1, 0, -1),
		FIntVector(0, 1, 1), FIntVector(0, 1, -1), FIntVector(0, -1, 1), FIntVector(0, -1, -1),

		// Corners
		FIntVector(1, 1, 1), FIntVector(1, 1, -1), FIntVector(1, -1, 1), FIntVector(1, -1, -1),
		FIntVector(-1, 1, 1), FIntVector(-1, 1, -1), FIntVector(-1, -1, 1), FIntVector(-1, -1, -1)
	};
}
