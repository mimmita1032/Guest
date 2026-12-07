// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/Data/DataAssets/GDialogueDataAsset.h"
#include "Guest/Subsystem/GQuestSubsystem.h"

FName UGDialogueDataAsset::ResolveStartNodeID(const UObject* WorldContextObject) const
{
	if (const UGQuestSubsystem* QuestSys = UGQuestSubsystem::Get(WorldContextObject))
	{
		for (const FDialogueEntryPoint& Entry : EntryPoints)
		{
			if (!Entry.NodeID.IsNone() && QuestSys->IsConditionMet(Entry.ConditionID))
			{
				return Entry.NodeID;
			}
		}
	}
	return StartNodeID;
}

const FDialogueNode* UGDialogueDataAsset::FindNode(FName NodeID) const
{
	if (!DialogueTable || NodeID.IsNone()) return nullptr;
	return DialogueTable->FindRow<FDialogueNode>(NodeID, TEXT(""));
}
