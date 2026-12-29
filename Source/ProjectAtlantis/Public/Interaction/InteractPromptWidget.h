// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractPromptWidget.generated.h"

/// Base class of the interact prompt widget. The Blueprint child decides how the prompt looks
UCLASS(Abstract, Blueprintable)
class PROJECTATLANTIS_API UInteractPromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Events

	/// Called when the prompt opens or closes
	///
	/// @param Open 0 is the small nearby marker, 1 is fully open and ready to press
	UFUNCTION(BlueprintImplementableEvent, Category = "Atlantis|Interaction")
	void OnOpenChanged(float Open);

	/// Called when the prompt appears, with the text of its object
	///
	/// @param PromptText Text to show next to the key, empty for no text
	UFUNCTION(BlueprintImplementableEvent, Category = "Atlantis|Interaction")
	void OnPromptTextChanged(const FText& PromptText);
};
