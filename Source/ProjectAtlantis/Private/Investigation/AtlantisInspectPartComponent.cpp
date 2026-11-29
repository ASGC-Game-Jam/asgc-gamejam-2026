// Copyright (c) 2026 ASGC

#include "Investigation/AtlantisInspectPartComponent.h"

void UAtlantisInspectPartComponent::SetPartEnabled(bool bEnabled)
{
	if (bPartEnabled == bEnabled)
	{
		return;
	}

	bPartEnabled = bEnabled;
	OnFocusableChanged.Broadcast(this);
}

void UAtlantisInspectPartComponent::MarkDiscovered()
{
	if (bDiscovered)
	{
		return;
	}

	bDiscovered = true;
	OnDiscovered.Broadcast(this);
	OnFocusableChanged.Broadcast(this);
}
