// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "AtlantisNavNodeVolume.generated.h"

class AAtlantisNavNode;

/**
 * Editor tool: fills its brush with a 3D grid of AAtlantisNavNode actors. Points where a swimming enemy wouldn't fit
 * (same capsule as the nav graph's link sweeps) or that are out of the water are skipped. Generated nodes are normal
 * actors afterwards: move or delete them by hand if needed. Editor-only, stripped from cooked builds.
 */
UCLASS(meta = (DisplayName = "Atlantis Nav Node Volume"))
class PROJECTATLANTIS_API AAtlantisNavNodeVolume : public AVolume
{
	GENERATED_BODY()

public:
	AAtlantisNavNodeVolume();

#if WITH_EDITOR
	/** Deletes the nodes this volume generated before, then fills the volume with a fresh grid. */
	UFUNCTION(CallInEditor, Category = "Atlantis|AI|Navigation")
	void GenerateNodes();

	/** Deletes every node this volume generated. */
	UFUNCTION(CallInEditor, Category = "Atlantis|AI|Navigation")
	void ClearNodes();
#endif

protected:
	/** Distance between neighbouring grid points. Keep it below the nav graph's Max Link Distance or nodes won't link. */
	UPROPERTY(EditAnywhere, Category = "Atlantis|AI|Navigation", meta = (ClampMin = 0, ForceUnits = "cm"))
	float NodeSpacing = 0.f;

	/** Skip grid points outside every water physics volume (ignored when the level has no water volumes, like the nav graph). */
	UPROPERTY(EditAnywhere, Category = "Atlantis|AI|Navigation")
	bool bOnlyInsideWater = true;

	/** Node class to spawn (a Blueprint child of AAtlantisNavNode works too). */
	UPROPERTY(EditAnywhere, Category = "Atlantis|AI|Navigation", meta = (NoClear))
	TSubclassOf<AAtlantisNavNode> NodeClass;

#if WITH_EDITORONLY_DATA
	/** Nodes spawned by the last Generate Nodes; Clear/Generate only ever delete these. */
	UPROPERTY(VisibleInstanceOnly, Category = "Atlantis|AI|Navigation")
	TArray<TSoftObjectPtr<AAtlantisNavNode>> GeneratedNodes;
#endif

private:
#if WITH_EDITOR
	void DestroyGeneratedNodes();
	/** Checks spacing, node class and grid size; shows a dialog and returns false if generating would be unsafe. */
	bool ValidateGeneration(const FIntVector& Counts) const;
#endif
};
