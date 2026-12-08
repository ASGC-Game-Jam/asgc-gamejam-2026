// Copyright (c) 2026 ASGC

#include "UI/HiddenWidgets.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

// Lifecycle

void FAtlantisHiddenWidgets::Hide(
	const UObject* WorldContext,
	const UUserWidget* Except,
	const TArray<TSubclassOf<UUserWidget>>& KeptClasses)
{
	// Top level only: hiding a parent (like the HUD root) already hides everything inside it

	TArray<UUserWidget*> OnScreenWidgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(WorldContext, OnScreenWidgets, UUserWidget::StaticClass(), true);

	for (UUserWidget* Widget : OnScreenWidgets)
	{
		if (!Widget || Widget == Except || !Widget->IsVisible())
		{
			continue;
		}

		// Kept classes stay on screen

		const bool bKept = KeptClasses.ContainsByPredicate([Widget](const TSubclassOf<UUserWidget>& KeptClass)
		{
			return KeptClass && Widget->IsA(KeptClass);
		});
		if (bKept)
		{
			continue;
		}

		HiddenWidgets.Add(Widget, Widget->GetVisibility());
		Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void FAtlantisHiddenWidgets::Restore()
{
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Hidden : HiddenWidgets)
	{
		if (UUserWidget* Widget = Hidden.Key.Get())
		{
			Widget->SetVisibility(Hidden.Value);
		}
	}
	HiddenWidgets.Reset();
}
