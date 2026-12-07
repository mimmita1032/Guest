// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/UI/Widget/GDialogueChoiceWidget.h"
#include "Guest/Utils/GuestBlueprintLibrary.h"
#include "CommonTextBlock.h"
#include "CommonButtonBase.h"

void UGDialogueChoiceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Btn_Choice)
	{
		Btn_Choice->OnClicked().AddUObject(this, &UGDialogueChoiceWidget::OnClicked);
	}

	if (Text_ChoiceContent && ChoiceWrapTextAt > 0.f)
	{
		// 선택지 목록은 내용 폭에 맞춰 줄어드는 상자 안에 있다. 부모 폭을 따라 접는 자동 줄바꿈은
		// 그 안에서 기준 폭을 잃고 짧은 문장까지 접어 버리므로, 정해 둔 폭에서만 접는다.
		Text_ChoiceContent->SetAutoWrapText(false);
		Text_ChoiceContent->SetWrapTextAt(ChoiceWrapTextAt);
	}
	else
	{
		// 폭을 정해 주지 않았으면 부모 슬롯이 준 폭에서 접는다 — 잘리는 것보다 낫다.
		UGuestBlueprintLibrary::ApplyAutoWrap(Text_ChoiceContent, ChoiceWrapTextAt);
	}
}

void UGDialogueChoiceWidget::SetupChoice(const FText& Label, FName NextNodeID)
{
	CachedNextNodeID = NextNodeID;
	if (Text_ChoiceContent)
	{
		Text_ChoiceContent->SetText(Label);
	}
}

void UGDialogueChoiceWidget::OnClicked()
{
	OnChoiceSelected.Broadcast(CachedNextNodeID);
}
