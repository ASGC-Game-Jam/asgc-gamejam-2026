// Copyright (c) 2026 ASGC

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AtlantisInspectWidget.generated.h"

class UAtlantisInspectableComponent;
class UAtlantisInspectorComponent;
class UAtlantisInspectPartComponent;
class UAtlantisInspectPartFocusComponent;
class UAtlantisInspectDiscoveryComponent;

UCLASS(Abstract, Blueprintable)
class PROJECTATLANTIS_API UAtlantisInspectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Called by the Presentation after the widget is on screen */
	void StartInspect(UAtlantisInspectorComponent* InInspector, UAtlantisInspectableComponent* Inspectable);

	/** Called by the Presentation before the widget is removed */
	void EndInspect(UAtlantisInspectableComponent* Inspectable);

	/** The Inspector that opened this screen*/
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	UAtlantisInspectorComponent* GetInspector() const { return Inspector.Get(); }

	/** Where the focused part is on screen, for a Canvas slot's position. False when no part is focused */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	bool GetFocusedPartScreenPosition(FVector2D& ScreenPosition) const;

	/** 0 to 1 while discovering a part, in step with the close-up: for the filling circle. 0 when not discovering */
	UFUNCTION(BlueprintPure, Category = "Atlantis|Discoveries|Inspection")
	float GetDiscoveryProgress() const;

protected:
	/** Show the prompt when Part is set, hide it when null. Also called on start if a part already faces the camera */
	UFUNCTION(BlueprintImplementableEvent, Category = "Atlantis|Discoveries|Inspection")
	void OnPartFocusChanged(UAtlantisInspectPartComponent* Part);

	/** Fill the screen here: name, description... from the Inspectable */
	UFUNCTION(BlueprintImplementableEvent, Category = "Atlantis|Discoveries|Inspection")
	void OnInspectStarted(UAtlantisInspectableComponent* Inspectable);

	/** The widget is removed right after this. Inspectable can be null if the object was destroyed mid-inspect */
	UFUNCTION(BlueprintImplementableEvent, Category = "Atlantis|Discoveries|Inspection")
	void OnInspectEnded(UAtlantisInspectableComponent* Inspectable);

private:
	UFUNCTION()
	void HandlePartFocusChanged(UAtlantisInspectPartComponent* NewPart, UAtlantisInspectPartComponent* OldPart);

	TWeakObjectPtr<UAtlantisInspectorComponent> Inspector;

	/** The player's part focus (next to the Inspector), if it has one */
	TWeakObjectPtr<UAtlantisInspectPartFocusComponent> PartFocus;

	/** The player's discovery (next to the Inspector), if it has one */
	TWeakObjectPtr<UAtlantisInspectDiscoveryComponent> Discovery;
};
