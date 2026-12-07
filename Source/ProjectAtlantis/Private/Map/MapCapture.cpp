// Copyright (c) 2026 ASGC

#include "Map/MapCapture.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Map/MapGeometrySource.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisMapCapture, Log, All);

// Lifecycle

AAtlantisMapCapture::AAtlantisMapCapture()
{
	PrimaryActorTick.bCanEverTick = false;

	PivotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PivotRoot"));
	SetRootComponent(PivotRoot);

	CaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CaptureComponent"));
	CaptureComponent->SetupAttachment(PivotRoot);

	// Draw only on request (SetView), never every frame

	CaptureComponent->bCaptureEveryFrame = false;
	CaptureComponent->bCaptureOnMovement = false;

	// Draw only the map geometry, through the full post-process chain, in linear color for UI display

	CaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	CaptureComponent->CaptureSource = ESceneCaptureSource::SCS_FinalToneCurveHDR;
}

// Map

bool AAtlantisMapCapture::BuildMap(APawn* Viewer)
{
	// Required config comes from the Blueprint child

	if (!Viewer || !GeometrySource)
	{
		UE_LOG(LogAtlantisMapCapture, Warning,
			TEXT("%s can't build the map: needs a viewer and a Geometry Source"), *GetName());
		return false;
	}

	if (!CreateRenderTarget())
	{
		return false;
	}

	ConfigureCapture();
	ConfigureCeilingCut(*Viewer);

	// Put the picked geometry on the show-only list

	TArray<UPrimitiveComponent*> Primitives;
	GeometrySource->GatherPrimitives(*GetWorld(), *Viewer, Primitives);

	CaptureComponent->ClearShowOnlyComponents();
	CaptureComponent->ShowOnlyComponents.Reserve(Primitives.Num());
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		CaptureComponent->ShowOnlyComponents.Add(Primitive);
	}
	MapPrimitiveCount = Primitives.Num();

	UE_LOG(LogAtlantisMapCapture, Log, TEXT("Map built with %d primitives"), MapPrimitiveCount);
	return true;
}

void AAtlantisMapCapture::SetView(
	const FVector& Pivot,
	const FRotator& Orientation,
	float Distance)
{
	// Pivot sits on the orbit point, the camera backs away from it along the view direction

	SetActorLocationAndRotation(Pivot, FRotator(Orientation.Pitch, Orientation.Yaw, 0.f));
	CaptureComponent->SetRelativeLocation(FVector(-Distance, 0.f, 0.f));

	if (RenderTarget)
	{
		CaptureComponent->CaptureScene();
	}
}

// Setup

bool AAtlantisMapCapture::CreateRenderTarget()
{
	// Match the screen so the map stays sharp full screen

	if (!GEngine || !GEngine->GameViewport)
	{
		UE_LOG(LogAtlantisMapCapture, Warning, TEXT("%s has no game viewport to size the map from"), *GetName());
		return false;
	}

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);

	const int32 Width = FMath::Max(1, FMath::RoundToInt(ViewportSize.X * RenderResolutionScale));
	const int32 Height = FMath::Max(1, FMath::RoundToInt(ViewportSize.Y * RenderResolutionScale));

	// Float target to hold the linear capture output

	RenderTarget = UKismetRenderingLibrary::CreateRenderTarget2D(this, Width, Height, RTF_RGBA16f);
	CaptureComponent->TextureTarget = RenderTarget;
	return RenderTarget != nullptr;
}

void AAtlantisMapCapture::ConfigureCapture()
{
	// Sky, fog and clouds aren't primitives, so the show-only list doesn't hide them

	FEngineShowFlags& Flags = CaptureComponent->ShowFlags;
	Flags.SetAtmosphere(false);
	Flags.SetCloud(false);
	Flags.SetFog(false);
	Flags.SetVolumetricFog(false);

	// The hologram reads depth and normals only, so camera effects are wasted work

	Flags.SetBloom(false);
	Flags.SetEyeAdaptation(false);
	Flags.SetMotionBlur(false);
	Flags.SetDepthOfField(false);

	// The engine silently skips blendables that aren't post-process materials

	const UMaterial* HologramBase = HologramMaterial ? HologramMaterial->GetMaterial() : nullptr;
	if (HologramMaterial && (!HologramBase || HologramBase->MaterialDomain != MD_PostProcess))
	{
		UE_LOG(LogAtlantisMapCapture, Warning,
			TEXT("%s Hologram Material %s isn't a Post Process material, the map will show as lit"),
			*GetName(), *HologramMaterial->GetName());
	}

	// The hologram material is the only post-process the map adds. Without one the meshes show as lit

	FPostProcessSettings& Settings = CaptureComponent->PostProcessSettings;
	Settings.WeightedBlendables.Array.Reset();
	if (HologramMaterial)
	{
		Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, HologramMaterial));
	}
	CaptureComponent->PostProcessBlendWeight = 1.f;

	// Level post-process volumes blend into scene captures. Their film grain and vignette are off on the map

	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = 0.f;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.f;

	// Post-process materials need a persistent view state, ours and the level volumes' alike.
	// Only keep one when there is a hologram, so the lit fallback doesn't get the level's underwater look

	CaptureComponent->bAlwaysPersistRenderingState = HologramMaterial != nullptr;
}

void AAtlantisMapCapture::ConfigureCeilingCut(const APawn& Viewer)
{
	CaptureComponent->bEnableClipPlane = bCutAboveViewer;
	if (!bCutAboveViewer)
	{
		return;
	}

	// The renderer ignores capture clip planes unless the project allows a global clip plane

	static const IConsoleVariable* AllowGlobalClipPlane =
		IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowGlobalClipPlane"));
	if (!AllowGlobalClipPlane || AllowGlobalClipPlane->GetInt() == 0)
	{
		UE_LOG(LogAtlantisMapCapture, Warning,
			TEXT("%s can't cut ceilings: enable \"Support global clip plane for Planar Reflections\" in Project Settings > Rendering"),
			*GetName());
	}

	// Horizontal plane above the viewer, keeping everything below it

	CaptureComponent->ClipPlaneBase = Viewer.GetActorLocation() + FVector::UpVector * CutHeightAboveViewer;
	CaptureComponent->ClipPlaneNormal = FVector::DownVector;
}
