// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "AtlantisCheatManager.generated.h"

/** A menu entry invokes the same command QA can use in the Unreal console. */
USTRUCT(BlueprintType)
struct FAtlantisDebugAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	FString Command;
};

/** Debug commands for builds where the Atlantis debug menu is available. */
UCLASS()
class PROJECTATLANTIS_API UAtlantisCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	UAtlantisCheatManager();

	/** Reloads the current standalone level with fresh player state, including oxygen. */
	UFUNCTION(Exec, BlueprintCallable, Category = "Atlantis|Debug")
	void RestartGame();

	/** Plays the caught sequence: fade out, respawn at the active checkpoint, enemies reset, fade in. */
	UFUNCTION(Exec, BlueprintCallable, Category = "Atlantis|Debug")
	void RespawnAtCheckpoint();

	/** Override in Blueprint to append commands, including Cheat Manager Extension commands. */
	UFUNCTION(BlueprintNativeEvent, Category = "Atlantis|Debug")
	TArray<FAtlantisDebugAction> GetDebugActions() const;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Atlantis|Debug")
	TArray<FAtlantisDebugAction> DebugActions;
};
