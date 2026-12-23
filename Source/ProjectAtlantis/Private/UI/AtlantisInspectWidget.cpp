// Copyright (c) 2026 ASGC

#include "UI/AtlantisInspectWidget.h"
#include "Discoveries/Inspection/InspectorComponent.h"
#include "Discoveries/Inspection/InspectPartFocusComponent.h"
#include "Discoveries/Inspection/InspectionComponent.h"
#include "GameFramework/Actor.h"

void UAtlantisInspectWidget::StartInspect(UAtlantisInspectorComponent* InInspector, UAtlantisInspectableComponent* Inspectable)
{
	Inspector = InInspector;
	OnInspectStarted(Inspectable);

	const AActor* Player = InInspector ? InInspector->GetOwner() : nullptr;
	InspectionComponent = Player ? Player->FindComponentByClass<UAtlantisInspectionComponent>() : nullptr;

	UAtlantisInspectPartFocusComponent* Focus = Player ? Player->FindComponentByClass<UAtlantisInspectPartFocusComponent>() : nullptr;
	if (Focus)
	{
		Focus->OnPartFocusChanged.AddDynamic(this, &UAtlantisInspectWidget::HandlePartFocusChanged);
		PartFocus = Focus;

		// The part focus may have reacted to the inspect starting before we were created
		if (UAtlantisInspectPartComponent* Focused = Focus->GetFocusedPart())
		{
			OnPartFocusChanged(Focused);
		}
	}
}

void UAtlantisInspectWidget::EndInspect(UAtlantisInspectableComponent* Inspectable)
{
	if (UAtlantisInspectPartFocusComponent* Focus = PartFocus.Get())
	{
		Focus->OnPartFocusChanged.RemoveDynamic(this, &UAtlantisInspectWidget::HandlePartFocusChanged);
	}
	PartFocus.Reset();
	InspectionComponent.Reset();

	OnInspectEnded(Inspectable);
	Inspector.Reset();
}

bool UAtlantisInspectWidget::GetFocusedPartScreenPosition(FVector2D& ScreenPosition) const
{
	const UAtlantisInspectPartFocusComponent* Focus = PartFocus.Get();
	return Focus && Focus->GetFocusedPartScreenPosition(ScreenPosition);
}

float UAtlantisInspectWidget::GetInspectionProgress() const
{
	const UAtlantisInspectionComponent* Inspection = InspectionComponent.Get();
	return Inspection ? Inspection->GetInspectionProgress() : 0.f;
}

void UAtlantisInspectWidget::HandlePartFocusChanged(UAtlantisInspectPartComponent* NewPart, UAtlantisInspectPartComponent* OldPart)
{
	OnPartFocusChanged(NewPart);
}
