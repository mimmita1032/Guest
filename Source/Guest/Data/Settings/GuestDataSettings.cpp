// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/Data/Settings/GuestDataSettings.h"
#include "Engine/DataTable.h"

UGuestDataSettings::UGuestDataSettings()
	: QuestDataTable(TEXT("/Game/Quest/DT_QuestData.DT_QuestData"))
	, SpacetimeDataTable(TEXT("/Game/Environment/Sky/DT_SpacetimeData.DT_SpacetimeData"))
{
}

UDataTable* UGuestDataSettings::LoadQuestDataTable() const
{
	return Cast<UDataTable>(QuestDataTable.TryLoad());
}

UDataTable* UGuestDataSettings::LoadSpacetimeDataTable() const
{
	return Cast<UDataTable>(SpacetimeDataTable.TryLoad());
}
