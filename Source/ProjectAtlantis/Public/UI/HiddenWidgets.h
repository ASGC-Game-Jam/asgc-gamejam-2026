// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Components/SlateWrapperTypes.h"
#include "Templates/SubclassOf.h"

class UUserWidget;

/// Hides every other widget on screen while a full-screen view is open, and restores them after
///
/// Only top-level widgets are hidden: hiding a parent (like the HUD root) already hides everything inside it
struct PROJECTATLANTIS_API FAtlantisHiddenWidgets
{
	// Lifecycle

	/// Collapses every visible top-level widget except the kept ones
	///
	/// @param WorldContext Object whose world's widgets are hidden
	/// @param Except The view's own widget, never hidden (may be null)
	/// @param KeptClasses Widgets of these classes, children included, stay on screen
	void Hide(
		const UObject* WorldContext,
		const UUserWidget* Except,
		const TArray<TSubclassOf<UUserWidget>>& KeptClasses
	);

	/// Gives the widgets Hide collapsed their old visibility back. Safe to call when nothing is hidden
	void Restore();

private:
	// Runtime State

	/// Widgets Hide collapsed, with the visibility each had. Weak so a widget removed meanwhile is just skipped
	TMap<TWeakObjectPtr<UUserWidget>, ESlateVisibility> HiddenWidgets;
};
