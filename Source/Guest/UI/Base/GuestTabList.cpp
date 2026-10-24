// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GuestTabList.h"
#include "GuestCommonTabButtonBase.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UGuestTabList::SetTabLabel(FName TabNameID, const FText& Label)
{
	TabLabels.Add(TabNameID, Label);
}

void UGuestTabList::HandleTabCreation_Implementation(FName TabNameID, UCommonButtonBase* TabButton)
{
	// 부모 로직 실행 (CommonUI 내부 처리를 위해 필수)
	Super::HandleTabCreation_Implementation(TabNameID, TabButton);

	if (!TabButton) return;

	if (VBox_Tabs)
	{
		// 세로 메뉴: 버튼은 자기 높이, 가로는 꽉 채운다.
		if (UVerticalBoxSlot* VSlot = VBox_Tabs->AddChildToVerticalBox(TabButton))
		{
			VSlot->SetHorizontalAlignment(HAlign_Fill);
			VSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
		}
	}
	else if (HBox_Tabs)
	{
		// 가로 탭: 같은 비율로 채운다.
		if (UHorizontalBoxSlot* HSlot = HBox_Tabs->AddChildToHorizontalBox(TabButton))
		{
			FSlateChildSize SizeRule;
			SizeRule.SizeRule = ESlateSizeRule::Fill;
			HSlot->SetSize(SizeRule);
		}
	}

	UGuestCommonTabButtonBase* GuestTab = Cast<UGuestCommonTabButtonBase>(TabButton);
	if (!GuestTab) return;

	if (const FText* Label = TabLabels.Find(TabNameID))
	{
		GuestTab->SetTabName(*Label);
		return;
	}

	// 옵션 화면의 기존 탭 ID 기본 라벨. 로컬라이즈 수집 대상.
	if (TabNameID == FName("Tab_General"))       GuestTab->SetTabName(NSLOCTEXT("GuestOptions", "Tab_General", "일반"));
	else if (TabNameID == FName("Tab_Graphics")) GuestTab->SetTabName(NSLOCTEXT("GuestOptions", "Tab_Graphics", "그래픽"));
	else if (TabNameID == FName("Tab_Sound"))    GuestTab->SetTabName(NSLOCTEXT("GuestOptions", "Tab_Sound", "소리"));
	else if (TabNameID == FName("Tab_Controls")) GuestTab->SetTabName(NSLOCTEXT("GuestOptions", "Tab_Controls", "입력"));
	else                                         GuestTab->SetTabName(FText::FromName(TabNameID));
}
