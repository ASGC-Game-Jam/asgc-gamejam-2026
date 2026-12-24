// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "DynamicMesh/DynamicMesh3.h"

class FFreeSpaceGrid;
class FMapReveal;

/// Numbers from one surface build, for the log
struct FMapSurfaceStats
{
	/// Triangles marching cubes made around the revealed open space
	int32 GeneratedTriangles = 0;

	/// Triangles kept on the map because they sit against a wall
	int32 KeptTriangles = 0;

	/// Triangles the mesh refused because they would make it non-manifold
	int32 RejectedTriangles = 0;

	/// Vertices in the finished mesh
	int32 Vertices = 0;

	/// Time the build took
	double Milliseconds = 0.0;
};

/// Builds the map's surface: a mesh around the revealed open space, kept only where it meets a wall
///
/// Marching cubes walks a field that is +1 inside revealed free cubes and -1 everywhere else,
/// sampled at cube centres, so the surface runs halfway between a revealed free cube and its
/// neighbour. A triangle stays only if every corner sits against a Wall cube, so there are no
/// roofs over open air and the map stays open where the reveal ends or the level isn't loaded.
/// Triangles face into the open space.
///
/// Vertex colours (primary colour overlay), read by the map materials:
/// - R: 1 where the open space at the vertex is water, 0 where it is air (land)
/// - G: height of the vertex across the grid's free space, 0 lowest to 1 highest
/// - B: 0, free for tech art
/// - A: 1, free for tech art
struct FMapSurfaceBuilder
{
	// Build

	/// Builds the surface around everything revealed so far
	///
	/// @param Grid Free-space grid the reveal belongs to
	/// @param Reveal Cubes the player has seen
	/// @param OutMesh Mesh in world space, emptied first
	/// @param OutStats Numbers from the build
	/// @return False if nothing is revealed yet or the revealed area is too big for one build
	static bool Build(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		UE::Geometry::FDynamicMesh3& OutMesh,
		FMapSurfaceStats& OutStats
	);
};
