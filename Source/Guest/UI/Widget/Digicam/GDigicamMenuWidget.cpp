// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamMenuWidget.h"

#include "Components/WidgetSwitcher.h"
#include "GDigicamTabBase.h"
#include "Guest/GameplayTags/GuestGameplayTags.h"
#include "Guest/UI/Base/GuestCommonButton.h"
#include "Guest/UI/Base/GuestTabList.h"
#include "Guest/UI/Subsystems/GuestUISubsystem.h"

#define LOCTEXT_NAMESPACE "DigicamMenu"

TArray<UGDigicamMenuWidget::FTabDef> UGDigicamMenuWidget::BuildTabDefs() const
{
	// ContentSwitcher 자식 순서: 0 Camera, 1 Collection, 2 Items, 3 Quest, 4 Save, 5 Skills, 6 Gallery
	return {
		{ FName("Tab_Camera"),     LOCTEXT("Tab_Camera", "카메라"),      0, FGameplayTag() },
		{ FName("Tab_Collection"), LOCTEXT("Tab_Collection", "컬렉션"),  1, FGameplayTag() },
		{ FName("Tab_Gallery"),    LOCTEXT("Tab_Gallery", "갤러리"),     6, FGameplayTag() },
		{ FName("Tab_Items"),      LOCTEXT("Tab_Items", "아이템"),       2, FGameplayTag() },
		{ FName("Tab_Quest"),      LOCTEXT("Tab_Quest", "퀘스트"),       3, FGameplayTag() },
		{ FName("Tab_Skills"),     LOCTEXT("Tab_Skills", "스킬"),        5, FGameplayTag() },
		{ FName("Tab_Save"),       LOCTEXT("Tab_Save", "저장"),          4, GuestGameplayTags::TAG_Widget_SaveBoard },
		{ FName("Tab_Load"),       LOCTEXT("Tab_Load", "불러오기"),     -1, GuestGameplayTags::TAG_Widget_LoadBoard },
	};
}

void UGDigicamMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (TabList_Menu)
	{
		for (const FTabDef& Def : BuildTabDefs())
		{
			TabList_Menu->SetTabLabel(Def.Id, Def.Label);
		}
		TabList_Menu->OnTabSelected.AddDynamic(this, &ThisClass::OnTabSelected);
	}
}

void UGDigicamMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 뷰포트에 올라온 뒤 한 번만 탭을 등록한다.
	if (TabList_Menu && TabButtonClass && ContentSwitcher && TabList_Menu->GetTabCount() == 0)
	{
		for (const FTabDef& Def : BuildTabDefs())
		{
			UWidget* Content = Def.SwitcherIndex >= 0 ? ContentSwitcher->GetWidgetAtIndex(Def.SwitcherIndex) : nullptr;
			TabList_Menu->RegisterTab(Def.Id, TabButtonClass, Content);
		}
	}
}

void UGDigicamMenuWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (TabList_Menu)
	{
		TabList_Menu->SelectTabByID(FName("Tab_Camera"));
	}
}

void UGDigicamMenuWidget::OnTabSelected(FName TabId)
{
	for (const FTabDef& Def : BuildTabDefs())
	{
		if (Def.Id != TabId) continue;

		if (Def.SwitcherIndex >= 0)
		{
			SwitchTab(Def.SwitcherIndex);
		}
		if (Def.PushWidgetTag.IsValid())
		{
			if (UGuestUISubsystem* UISys = GetUISubsystem())
			{
				UISys->PushWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, Def.PushWidgetTag);
			}
		}
		return;
	}
}

void UGDigicamMenuWidget::SwitchTab(int32 TabIndex)
{
	if (!ContentSwitcher) return;

	if (UGDigicamTabBase* OldTab = Cast<UGDigicamTabBase>(ContentSwitcher->GetActiveWidget()))
	{
		OldTab->OnTabDeactivated();
	}

	ContentSwitcher->SetActiveWidgetIndex(TabIndex);

	if (UGDigicamTabBase* NewTab = Cast<UGDigicamTabBase>(ContentSwitcher->GetActiveWidget()))
	{
		NewTab->OnTabActivated();
	}
}

TOptional<FUIInputConfig> UGDigicamMenuWidget::GetDesiredInputConfig() const
{
	if (const UGuestUISubsystem* UISys = GetUISubsystem())
	{
		return UISys->GetDesiredUIInputConfig();
	}
	return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture);
}

#undef LOCTEXT_NAMESPACE
