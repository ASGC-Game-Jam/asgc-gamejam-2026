// Copyright (c) 2026 ASGC

// TEMPORARY (#765): shows the map capture full screen before the map screen (#764) exists.
// Remove once the map widget and component land.

#if !UE_BUILD_SHIPPING

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Map/MapCapture.h"
#include "Misc/PackageName.h"
#include "Styling/SlateBrush.h"
#include "Widgets/Images/SImage.h"

DEFINE_LOG_CATEGORY_STATIC(LogAtlantisMapPreview, Log, All);

namespace AtlantisMapPreview
{
	// Runtime State

	/// Capture spawned by the preview, if open
	TWeakObjectPtr<AAtlantisMapCapture> Capture;

	/// Full-screen image added to the game viewport, if open
	TSharedPtr<SWidget> Widget;

	/// Brush showing the capture's render target
	FSlateBrush Brush;

	// Helpers

	/// Removes the image and destroys the capture
	void Close()
	{
		if (Widget.IsValid() && GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		}
		Widget.Reset();
		Brush.SetResourceObject(nullptr);

		if (AAtlantisMapCapture* Existing = Capture.Get())
		{
			Existing->Destroy();
		}
		Capture.Reset();
	}

	/// Closes the preview when its world goes away (end of PIE), so no Slate widget or
	/// render target pointer outlives it
	///
	/// @param World World being torn down
	void HandleWorldTearDown(UWorld* World)
	{
		const AAtlantisMapCapture* Existing = Capture.Get();
		if (Widget.IsValid() && (!Existing || Existing->GetWorld() == World))
		{
			Close();
		}
	}

	/// Hooks HandleWorldTearDown once
	void BindWorldTearDown()
	{
		static bool bBound = false;
		if (!bBound)
		{
			FWorldDelegates::OnWorldBeginTearDown.AddStatic(&HandleWorldTearDown);
			bBound = true;
		}
	}

	/// Loads a capture Blueprint class from an asset path, short (/Game/Dir/BP_Name) or full
	/// (/Game/Dir/BP_Name.BP_Name_C)
	///
	/// @param Path Asset path of the capture Blueprint
	/// @return The class, or null if it doesn't load
	UClass* LoadCaptureClass(const FString& Path)
	{
		if (UClass* Class = LoadClass<AAtlantisMapCapture>(nullptr, *Path))
		{
			return Class;
		}

		// Short path: build the generated class path from the asset name

		const FString AssetName = FPackageName::GetShortName(Path);
		return LoadClass<AAtlantisMapCapture>(nullptr, *FString::Printf(TEXT("%s.%s_C"), *Path, *AssetName));
	}

	// Commands

	/// Atlantis.Map.Preview <CaptureBlueprintPath> toggles the preview
	void TogglePreview(
		const TArray<FString>& Args,
		UWorld* World)
	{
		// Second call closes

		if (Capture.IsValid() || Widget.IsValid())
		{
			Close();
			return;
		}

		APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		UClass* CaptureClass = Args.Num() > 0 ? LoadCaptureClass(Args[0]) : nullptr;
		if (!Pawn || !CaptureClass || !GEngine || !GEngine->GameViewport)
		{
			UE_LOG(LogAtlantisMapPreview, Warning,
				TEXT("Usage in PIE: Atlantis.Map.Preview /Game/Path/BP_MapCapture (needs a possessed pawn)"));
			return;
		}

		// Spawn the capture, build the map and frame the player

		AAtlantisMapCapture* NewCapture = World->SpawnActor<AAtlantisMapCapture>(CaptureClass);
		if (!NewCapture || !NewCapture->BuildMap(Pawn))
		{
			if (NewCapture)
			{
				NewCapture->Destroy();
			}
			return;
		}
		Capture = NewCapture;

		const FRotator Orientation(NewCapture->OpenPitch, PlayerController->GetControlRotation().Yaw, 0.f);
		NewCapture->SetView(Pawn->GetActorLocation(), Orientation, NewCapture->OpenDistance);

		// Show the render target over the whole game viewport

		UTextureRenderTarget2D* RenderTarget = NewCapture->GetRenderTarget();
		Brush.SetResourceObject(RenderTarget);
		Brush.ImageSize = FVector2D(RenderTarget->SizeX, RenderTarget->SizeY);
		Brush.DrawAs = ESlateBrushDrawType::Image;

		Widget = SNew(SImage).Image(&Brush);
		GEngine->GameViewport->AddViewportWidgetContent(Widget.ToSharedRef());
		BindWorldTearDown();

		UE_LOG(LogAtlantisMapPreview, Log, TEXT("Map preview open with %d primitives"),
			NewCapture->GetMapPrimitiveCount());
	}

	/// Atlantis.Map.PreviewView <Yaw> <Pitch> <Distance> re-frames the open preview around the player
	void SetPreviewView(
		const TArray<FString>& Args,
		UWorld* World)
	{
		AAtlantisMapCapture* Existing = Capture.Get();
		APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (!Existing || !Pawn || Args.Num() < 3)
		{
			UE_LOG(LogAtlantisMapPreview, Warning,
				TEXT("Usage with the preview open: Atlantis.Map.PreviewView <Yaw> <Pitch> <Distance>"));
			return;
		}

		const FRotator Orientation(FCString::Atof(*Args[1]), FCString::Atof(*Args[0]), 0.f);
		Existing->SetView(Pawn->GetActorLocation(), Orientation, FCString::Atof(*Args[2]));
	}

	FAutoConsoleCommandWithWorldAndArgs PreviewCommand(
		TEXT("Atlantis.Map.Preview"),
		TEXT("TEMP: toggles a full-screen holographic map preview. Arg: capture Blueprint path"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TogglePreview));

	FAutoConsoleCommandWithWorldAndArgs PreviewViewCommand(
		TEXT("Atlantis.Map.PreviewView"),
		TEXT("TEMP: re-frames the map preview. Args: Yaw Pitch Distance"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetPreviewView));
}

#endif // !UE_BUILD_SHIPPING
