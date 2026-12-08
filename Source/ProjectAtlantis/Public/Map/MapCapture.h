// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MapCapture.generated.h"

class APawn;
class UAtlantisMapGeometrySource;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneCaptureComponent2D;
class USceneComponent;
class UTextureRenderTarget2D;

/// Renders the holographic map into a render target
///
/// Spawned when the map opens and destroyed when it closes. Draws only the level geometry the
/// geometry source picks, opaque. The look comes from an optional post-process material made
/// by tech art; without it the geometry shows as lit. Captures only when the view changes
UCLASS(Abstract, Blueprintable, NotPlaceable)
class PROJECTATLANTIS_API AAtlantisMapCapture : public AActor
{
	GENERATED_BODY()

public:
	// Lifecycle

	AAtlantisMapCapture();

	// Map

	/// Picks the geometry, creates the render target and draws the first frame
	///
	/// @param Viewer Pawn the map is opened for
	/// @return False if the viewer or the Geometry Source is missing
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Map")
	bool BuildMap(APawn* Viewer);

	/// Moves the map camera to orbit a point and draws a new frame
	///
	/// @param Pivot World point the camera orbits and looks at
	/// @param Orientation Direction the camera looks in, roll ignored
	/// @param Distance How far the camera sits from the pivot
	UFUNCTION(BlueprintCallable, Category = "Atlantis|Map")
	void SetView(
		const FVector& Pivot,
		const FRotator& Orientation,
		float Distance
	);

	// Queries

	/// The texture the map is drawn into, null before BuildMap
	UFUNCTION(BlueprintPure, Category = "Atlantis|Map")
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

	/// How many primitives the map draws
	UFUNCTION(BlueprintPure, Category = "Atlantis|Map")
	int32 GetMapPrimitiveCount() const { return MapPrimitiveCount; }

	/// World height of the floor the player was on when the map was built, or the player's own
	/// height when no floor was found below them
	UFUNCTION(BlueprintPure, Category = "Atlantis|Map")
	float GetFloorHeight() const { return FloorHeight; }

	/// World height of the ceiling cut, only meaningful while Cut Above Floor is on
	UFUNCTION(BlueprintPure, Category = "Atlantis|Map")
	float GetCutHeight() const { return CutHeight; }

	// Authored Data

	/// Decides which level geometry appears on the map
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Atlantis|Map")
	TObjectPtr<UAtlantisMapGeometrySource> GeometrySource;

	/// Post-process material that gives the map its hologram look. Optional, owned by tech art;
	/// the meshes show as lit until one is set
	///
	/// What it receives: only the map geometry is drawn, so Scene Depth and World Normal hold
	/// just the map, and empty pixels have sky-far depth. The level's post-process volumes still
	/// blend into this capture, so the look should be built from depth and normals, not Scene Color,
	/// and run after them (After Tonemapping, high Blendable Priority). It must write alpha (Output Alpha
	/// on, Opacity 1) or the map shows see-through in UI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map")
	TObjectPtr<UMaterialInterface> HologramMaterial;

	/// Render target size as a fraction of the game viewport
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map", meta = (ClampMin = "0.1", ClampMax = "1"))
	float RenderResolutionScale = 1.f;

	/// Camera pitch the map opens with, negative looks down
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Camera", meta = (Units = "deg"))
	float OpenPitch = 0.f;

	/// Camera distance from the player the map opens with
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Camera", meta = (ClampMin = "0", Units = "cm"))
	float OpenDistance = 0.f;

	/// Cuts away all geometry a set height above the floor the player is on, so ceilings, roofs and
	/// the upper part of the room's walls don't hide the floor. The cut follows the player's floor,
	/// not the player, so it stays the same while they swim up and down inside a room.
	/// Needs "Support global clip plane for Planar Reflections" in the project's rendering settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut")
	bool bCutAboveFloor = false;

	/// How far above the player's floor the cut sits. Low cuts show more floor, like a floor plan
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut", meta = (EditCondition = "bCutAboveFloor", Units = "cm"))
	float CutHeightAboveFloor = 0.f;

	/// How far below the player the floor probes reach. A player swimming higher than this above
	/// any floor counts as floating, and the cut is measured from the player instead
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbeDistance = 0.f;

	/// Radius of the ring of extra floor probes around the player. The floor is the middle height
	/// of all probe hits, so a small step or rock right under the player doesn't decide it
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbeRadius = 0.f;

	/// Number of probes on the ring, on top of the one straight down
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut", meta = (ClampMin = "0"))
	int32 FloorProbeCount = 0;

	/// Hides everything between the camera and the point it orbits, so walls never cover the player
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Cutaway")
	bool bCutAwayInFrontOfPivot = false;

	/// How much geometry stays in front of the orbit point, toward the camera
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Cutaway", meta = (EditCondition = "bCutAwayInFrontOfPivot", ClampMin = "0", Units = "cm"))
	float CutawayKeptDepth = 0.f;

	/// Scalar parameter of the Hologram Material that receives the player's floor height (world Z),
	/// e.g. to colour the map by height relative to the player. Not set if None
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Hologram Data")
	FName FloorHeightParameter;

	/// Scalar parameter of the Hologram Material that receives the ceiling cut height (world Z),
	/// e.g. to highlight where geometry was cut. Only set while the cut is on, and not set if None
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Hologram Data")
	FName CutHeightParameter;

protected:
	// Components

	/// What the camera orbits, placed at the pivot
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atlantis|Map")
	TObjectPtr<USceneComponent> PivotRoot;

	/// Draws the map geometry. Field of view and extra show flags can be set in the Blueprint
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atlantis|Map")
	TObjectPtr<USceneCaptureComponent2D> CaptureComponent;

private:
	// Setup

	/// Creates a render target the size of the game viewport times RenderResolutionScale
	///
	/// @return False if there is no game viewport to size it from
	bool CreateRenderTarget();

	/// Applies the capture settings the hologram relies on
	void ConfigureCapture();

	/// Finds the floor the viewer is on and places the ceiling cut above it, or turns the cut off
	///
	/// @param Viewer Pawn the map is opened for
	void ConfigureCeilingCut(const APawn& Viewer);

	/// Probes down from the viewer for the floor they are on
	///
	/// @param Viewer Pawn the map is opened for
	/// @return Floor height (world Z), or the viewer's own height if no floor is in reach
	float FindFloorHeight(const APawn& Viewer) const;

	/// Passes the floor and cut heights to the hologram material
	void ApplyHologramParameters();

	// Runtime State

	/// Texture the map is drawn into
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	/// Instance of the Hologram Material that receives the map's height parameters
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HologramInstance;

	/// Number of primitives on the show-only list
	int32 MapPrimitiveCount = 0;

	/// Floor height found when the map was built
	float FloorHeight = 0.f;

	/// Ceiling cut height set when the map was built
	float CutHeight = 0.f;
};
