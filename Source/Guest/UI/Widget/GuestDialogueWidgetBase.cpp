// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/UI/Widget/GuestDialogueWidgetBase.h"
#include "Guest/Data/DataAssets/GDialogueDataAsset.h"
#include "Guest/Data/DataTable/GDialogueTypes.h"
#include "Guest/UI/Widget/GDialogueChoiceWidget.h"
#include "Guest/Subsystem/GQuestSubsystem.h"
#include "Guest/Utils/GuestBlueprintLibrary.h"
#include "CommonTextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UGuestDialogueWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 대사는 데이터에서 오는 가변 길이라 WBP 설정에만 맡기면
	// 전체화면에서 화면 밖으로 잘린다. 코드에서 줄바꿈을 보장한다.
	UGuestBlueprintLibrary::ApplyAutoWrap(Text_DialogueLine, DialogueWrapTextAt);
}

void UGuestDialogueWidgetBase::StartDialogueSession(UGDialogueDataAsset* InAsset)
{
	if (!InAsset) return;
	CurrentDialogueAsset = InAsset;
	// 말을 걸 때마다 퀘스트 상태로 첫 노드를 다시 고른다 — 늘 같은 첫마디가 나오지 않게.
	CurrentNodeID = InAsset->ResolveStartNodeID(this);
	ShowCurrentNode();
}

void UGuestDialogueWidgetBase::ResetDialogueSession()
{
	CurrentDialogueAsset = nullptr;
	CurrentNodeID = NAME_None;
	if (Box_Choices) Box_Choices->ClearChildren();
}

void UGuestDialogueWidgetBase::ShowCurrentNode()
{
	if (!CurrentDialogueAsset) return;

	const FDialogueNode* Node = CurrentDialogueAsset->FindNode(CurrentNodeID);
	if (!Node)
	{
		DeactivateWidget();
		return;
	}

	if (Text_SpeakerName)  Text_SpeakerName->SetText(Node->SpeakerName);
	if (Text_DialogueLine) Text_DialogueLine->SetText(Node->DialogueText);

	if (!Node->QuestEventID.IsNone())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UGQuestSubsystem* QuestSys = GI->GetSubsystem<UGQuestSubsystem>())
			{
				QuestSys->AcceptQuest(Node->QuestEventID);
			}
		}
	}

	UGQuestSubsystem::ReportObjective(this, Node->TalkObjectiveID);

	PopulateChoices(*Node);
}

void UGuestDialogueWidgetBase::PopulateChoices(const FDialogueNode& Node)
{
	if (!Box_Choices || !ChoiceWidgetClass) return;

	Box_Choices->ClearChildren();
	Box_Choices->SetVisibility(ESlateVisibility::Visible);

	const UGQuestSubsystem* QuestSys = UGQuestSubsystem::Get(this);
	for (const FDialogueChoice& Choice : Node.Choices)
	{
		if (QuestSys && !QuestSys->IsConditionMet(Choice.ConditionID)) continue;
		AddChoiceEntry(Choice.ChoiceText, Choice.NextNodeID);
	}
	if (Box_Choices->GetChildrenCount() > 0) return;

	if (Node.Choices.Num() > 0)
	{
		// 선택지는 있는데 조건에 다 걸러졌다. 누를 것이 없으면 대화에 갇히므로 나갈 길을 낸다.
		AddChoiceEntry(NSLOCTEXT("GuestDialogue", "EndDialogue", "대화 종료"), NAME_None);
		return;
	}

	// 선택지가 없는 노드 — 응답 한 줄이 곧 "다음"이다.
	FText Label = Node.PlayerResponseText;
	if (Label.IsEmpty())
	{
		Label = Node.NextNodeID.IsNone()
			? NSLOCTEXT("GuestDialogue", "EndDialogue", "대화 종료")
			: NSLOCTEXT("GuestDialogue", "Continue", "계속");
	}
	AddChoiceEntry(Label, Node.NextNodeID);
}

void UGuestDialogueWidgetBase::AddChoiceEntry(const FText& Label, FName NextNodeID)
{
	UGDialogueChoiceWidget* ChoiceWidget =
		CreateWidget<UGDialogueChoiceWidget>(this, ChoiceWidgetClass);
	if (!ChoiceWidget) return;

	ChoiceWidget->SetupChoice(Label, NextNodeID);
	ChoiceWidget->OnChoiceSelected.AddUObject(this, &UGuestDialogueWidgetBase::OnChoiceSelected);

	if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Box_Choices->AddChild(ChoiceWidget)))
	{
		VSlot->SetHorizontalAlignment(HAlign_Fill);
		VSlot->SetPadding(FMargin(0.f, 4.f));
	}
}

void UGuestDialogueWidgetBase::AdvanceTo(FName NextNodeID)
{
	if (NextNodeID.IsNone())
	{
		DeactivateWidget();
		return;
	}
	CurrentNodeID = NextNodeID;
	ShowCurrentNode();
}

void UGuestDialogueWidgetBase::OnChoiceSelected(FName NextNodeID)
{
	AdvanceTo(NextNodeID);
}
