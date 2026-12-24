// Copyright (c) 2026 ASGC

#include "Map/MapSurfaceBuilder.h"

#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "Generators/MarchingCubes.h"
#include "HAL/PlatformTime.h"
#include "Map/FreeSpace/FreeSpaceGrid.h"
#include "Map/FreeSpace/FreeSpaceNeighbours.h"
#include "Map/MapReveal.h"
#include "VectorUtil.h"

namespace MapSurfaceBuilder
{
	using namespace UE::Geometry;

	/// Fraction of a cube a vertex is nudged along an axis to find the two cubes it sits between
	constexpr double VertexNudge = 0.25;

	/// What lies on either side of a surface vertex
	struct FSurfaceVertex
	{
		/// The cube on the closed side is a Wall
		bool bOnWall = false;

		/// The cube on the open side is water
		bool bWater = false;

		/// Direction from the closed cube to the open cube
		FVector OpenDirection = FVector::ZeroVector;
	};

	/// One build in progress
	struct FSurfaceBuild
	{
		/// Grid the reveal belongs to
		const FFreeSpaceGrid& Grid;

		/// Cubes the player has seen
		const FMapReveal& Reveal;

		/// Marching cubes output
		const FMarchingCubes& Generator;

		/// Mesh being filled
		FDynamicMesh3& Mesh;

		/// Numbers from the build
		FMapSurfaceStats& Stats;

		/// World Z of the bottom of the grid's free space
		double Bottom = 0.0;

		/// World height of the grid's free space
		double Height = 1.0;

		/// Sides of each generated vertex, indexed like the generator's vertices
		TArray<FSurfaceVertex> Vertices;

		/// Mesh vertex of each generated vertex, INDEX_NONE until a kept triangle uses it
		TArray<int32> MeshVertexIds;
	};

	/// True if the cube is free space the player has seen, the inside of the surface
	bool IsOpen(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		const FIntVector& Cell)
	{
		return Reveal.IsRevealed(Cell) && Grid.IsFree(Cell);
	}

	/// Smallest and largest revealed cube on each axis
	///
	/// @param Reveal Cubes the player has seen
	/// @param OutMin Smallest cube on each axis
	/// @param OutMax Largest cube on each axis
	/// @return False when nothing is revealed
	bool GetRevealedBounds(
		const FMapReveal& Reveal,
		FIntVector& OutMin,
		FIntVector& OutMax)
	{
		OutMin = FIntVector(TNumericLimits<int32>::Max());
		OutMax = FIntVector(TNumericLimits<int32>::Lowest());
		Reveal.ForEachRevealed([&OutMin, &OutMax](const FIntVector& Cell)
		{
			OutMin = FIntVector(FMath::Min(OutMin.X, Cell.X), FMath::Min(OutMin.Y, Cell.Y), FMath::Min(OutMin.Z, Cell.Z));
			OutMax = FIntVector(FMath::Max(OutMax.X, Cell.X), FMath::Max(OutMax.Y, Cell.Y), FMath::Max(OutMax.Z, Cell.Z));
		});
		return Reveal.GetRevealedCount() > 0;
	}

	/// Adds a seed on every face of an open cube that borders a closed cube, where the surface crosses
	///
	/// @param Grid Grid the cube belongs to
	/// @param Reveal Cubes the player has seen
	/// @param Cell Open cube
	/// @param OutSeeds Seeds to add to
	void AddFaceSeeds(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		const FIntVector& Cell,
		TArray<FVector3d>& OutSeeds)
	{
		for (const FIntVector& Offset : FreeSpaceNeighbours::Faces)
		{
			if (!IsOpen(Grid, Reveal, Cell + Offset))
			{
				OutSeeds.Add((Grid.CellToWorld(Cell) + Grid.CellToWorld(Cell + Offset)) * 0.5);
			}
		}
	}

	/// Seeds for marching cubes on every face where revealed open space meets anything else,
	/// so every separate piece of surface is found
	///
	/// @param Grid Grid the reveal belongs to
	/// @param Reveal Cubes the player has seen
	/// @param OutSeeds Seeds found
	void GatherSeeds(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		TArray<FVector3d>& OutSeeds)
	{
		Reveal.ForEachRevealed([&](const FIntVector& Cell)
		{
			if (IsOpen(Grid, Reveal, Cell))
			{
				AddFaceSeeds(Grid, Reveal, Cell, OutSeeds);
			}
		});
	}

	/// Sides of a vertex sitting on the face between two cubes
	///
	/// @param Grid Grid the cubes belong to
	/// @param Reveal Cubes the player has seen
	/// @param First Cube on one side of the face
	/// @param Second Cube on the other side
	/// @return The sides, not on a wall if both cubes are open or both closed
	FSurfaceVertex ClassifyFacePair(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		const FIntVector& First,
		const FIntVector& Second)
	{
		const bool bFirstOpen = IsOpen(Grid, Reveal, First);
		if (bFirstOpen == IsOpen(Grid, Reveal, Second))
		{
			return FSurfaceVertex();
		}

		const FIntVector& Open = bFirstOpen ? First : Second;
		const FIntVector& Closed = bFirstOpen ? Second : First;

		FSurfaceVertex Result;
		Result.bOnWall = Grid.GetCell(Closed) == EFreeSpaceCell::Wall;
		Result.bWater = Grid.GetCell(Open) == EFreeSpaceCell::FreeWater;
		Result.OpenDirection = FVector(Open - Closed);
		return Result;
	}

	/// Sides of a generated vertex. Vertices sit halfway between two neighbouring cube centres,
	/// so nudging along the axis that joins them lands in two different cubes
	///
	/// @param Grid Grid the reveal belongs to
	/// @param Reveal Cubes the player has seen
	/// @param Position Vertex position
	/// @return The sides, not on a wall if no axis crosses a cube face
	FSurfaceVertex ClassifyVertex(
		const FFreeSpaceGrid& Grid,
		const FMapReveal& Reveal,
		const FVector& Position)
	{
		const double Nudge = Grid.GetCubeSize() * VertexNudge;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			FVector Offset = FVector::ZeroVector;
			Offset[Axis] = Nudge;

			const FIntVector Low = Grid.WorldToCell(Position - Offset);
			const FIntVector High = Grid.WorldToCell(Position + Offset);
			if (Low != High)
			{
				return ClassifyFacePair(Grid, Reveal, Low, High);
			}
		}
		return FSurfaceVertex();
	}

	/// Works out the sides of every generated vertex
	void ClassifyVertices(FSurfaceBuild& Build)
	{
		const int32 Count = Build.Generator.Vertices.Num();
		Build.Vertices.SetNum(Count);
		Build.MeshVertexIds.Init(INDEX_NONE, Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Build.Vertices[Index] = ClassifyVertex(Build.Grid, Build.Reveal, Build.Generator.Vertices[Index]);
		}
	}

	/// World Z range of the grid's free space, which the height colour spans
	void MeasureHeightRange(FSurfaceBuild& Build)
	{
		int32 MinZ = 0;
		int32 MaxZ = 0;
		if (!Build.Grid.GetFreeHeightRange(MinZ, MaxZ))
		{
			return;
		}

		const double HalfCube = Build.Grid.GetCubeSize() * 0.5;
		Build.Bottom = Build.Grid.CellToWorld(FIntVector(0, 0, MinZ)).Z - HalfCube;
		const double Top = Build.Grid.CellToWorld(FIntVector(0, 0, MaxZ)).Z + HalfCube;
		Build.Height = FMath::Max(Top - Build.Bottom, UE_SMALL_NUMBER);
	}

	/// Mesh vertex for a generated vertex, added with its colour the first time a triangle uses it.
	/// Vertices and colours are added together, so a vertex and its colour share an index
	///
	/// @param Build Build in progress
	/// @param GeneratedId Index of the generated vertex
	/// @return Mesh vertex index
	int32 GetOrAddVertex(
		FSurfaceBuild& Build,
		int32 GeneratedId)
	{
		int32& MeshId = Build.MeshVertexIds[GeneratedId];
		if (MeshId != INDEX_NONE)
		{
			return MeshId;
		}

		const FVector& Position = Build.Generator.Vertices[GeneratedId];
		const float Water = Build.Vertices[GeneratedId].bWater ? 1.f : 0.f;
		const float Height = static_cast<float>(FMath::Clamp((Position.Z - Build.Bottom) / Build.Height, 0.0, 1.0));

		MeshId = Build.Mesh.AppendVertex(Position);
		Build.Mesh.Attributes()->PrimaryColors()->AppendElement(FVector4f(Water, Height, 0.f, 1.f));
		return MeshId;
	}

	/// Adds a generated triangle to the mesh if all its corners sit against a wall, turned to face
	/// the open space
	///
	/// @param Build Build in progress
	/// @param Triangle Generated vertex indices
	void AddTriangle(
		FSurfaceBuild& Build,
		const FIndex3i& Triangle)
	{
		// Only surface against a wall is drawn

		const FSurfaceVertex& First = Build.Vertices[Triangle.A];
		if (!First.bOnWall || !Build.Vertices[Triangle.B].bOnWall || !Build.Vertices[Triangle.C].bOnWall)
		{
			return;
		}

		// Turn it to face the open space

		const TArray<FVector3d>& Positions = Build.Generator.Vertices;
		const FVector Normal = VectorUtil::Normal(Positions[Triangle.A], Positions[Triangle.B], Positions[Triangle.C]);
		const FIndex3i Facing = Normal.Dot(First.OpenDirection) >= 0.0 ? Triangle : FIndex3i(Triangle.A, Triangle.C, Triangle.B);

		// Add it with its colours

		const FIndex3i MeshTriangle(
			GetOrAddVertex(Build, Facing.A),
			GetOrAddVertex(Build, Facing.B),
			GetOrAddVertex(Build, Facing.C));
		const int32 TriangleId = Build.Mesh.AppendTriangle(MeshTriangle);
		if (TriangleId < 0)
		{
			++Build.Stats.RejectedTriangles;
			return;
		}

		Build.Mesh.Attributes()->PrimaryColors()->SetTriangle(TriangleId, MeshTriangle);
		++Build.Stats.KeptTriangles;
	}
}

// Build

bool FMapSurfaceBuilder::Build(
	const FFreeSpaceGrid& Grid,
	const FMapReveal& Reveal,
	UE::Geometry::FDynamicMesh3& OutMesh,
	FMapSurfaceStats& OutStats)
{
	using namespace MapSurfaceBuilder;

	const double StartSeconds = FPlatformTime::Seconds();
	OutMesh.Clear();
	OutStats = FMapSurfaceStats();

	// Marching cubes runs over the revealed cubes plus one cube around them, its corners on cube centres

	FIntVector MinCell;
	FIntVector MaxCell;
	if (!GetRevealedBounds(Reveal, MinCell, MaxCell))
	{
		return false;
	}

	FMarchingCubes Generator;
	const FIntVector Span = MaxCell - MinCell + FIntVector(3);
	if (Span.GetMax() >= Generator.SafetyMaxDimension)
	{
		return false;
	}

	const double CubeSize = Grid.GetCubeSize();
	Generator.CubeSize = CubeSize;
	Generator.Bounds = FAxisAlignedBox3d(
		Grid.CellToWorld(MinCell - FIntVector(1)),
		Grid.CellToWorld(MaxCell + FIntVector(1)) + FVector(CubeSize * 0.5));
	Generator.bParallelCompute = false;
	Generator.Implicit = [&Grid, &Reveal](const FVector3d& Position)
	{
		return IsOpen(Grid, Reveal, Grid.WorldToCell(Position)) ? 1.0 : -1.0;
	};

	// Walk the surface from every face where revealed open space ends

	TArray<FVector3d> Seeds;
	GatherSeeds(Grid, Reveal, Seeds);
	Generator.GenerateContinuation(Seeds);
	OutStats.GeneratedTriangles = Generator.Triangles.Num();

	// Keep the triangles against walls, with colours

	OutMesh.EnableAttributes();
	OutMesh.Attributes()->EnablePrimaryColors();

	FSurfaceBuild Build{Grid, Reveal, Generator, OutMesh, OutStats};
	MeasureHeightRange(Build);
	ClassifyVertices(Build);
	for (const FIndex3i& Triangle : Generator.Triangles)
	{
		AddTriangle(Build, Triangle);
	}

	// Smooth normals for lit materials

	FMeshNormals::InitializeOverlayToPerVertexNormals(OutMesh.Attributes()->PrimaryNormals(), false);

	OutStats.Vertices = OutMesh.VertexCount();
	OutStats.Milliseconds = (FPlatformTime::Seconds() - StartSeconds) * 1e3;
	return true;
}
