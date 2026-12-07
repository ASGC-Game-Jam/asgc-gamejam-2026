// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MapCapture.generated.h"

class APawn;
class UAtlantisMapGeometrySource;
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
	/// and run after them (After Tonemapping, high Blendable Priority)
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

	/// Cuts away all geometry above the player so cave ceilings don't hide the floor.
	/// Needs "Support global clip plane for Planar Reflections" in the project's rendering settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut")
	bool bCutAboveViewer = false;

	/// How far above the player's position the cut sits
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Atlantis|Map|Ceiling Cut", meta = (EditCondition = "bCutAboveViewer", Units = "cm"))
	float CutHeightAboveViewer = 0.f;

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

	/// Places the ceiling cut above the viewer, or turns it off
	///
	/// @param Viewer Pawn the map is opened for
	void ConfigureCeilingCut(const APawn& Viewer);

	// Runtime State

	/// Texture the map is drawn into
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	/// Number of primitives on the show-only list
	int32 MapPrimitiveCount = 0;
};
