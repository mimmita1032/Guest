// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Guest/UI/Base/GuestActivatableBase.h"
#include "GDigicamMenuWidget.generated.h"

class UWidgetSwitcher;
class UGuestTabList;
class UGuestCommonButton;

/**
 * UGDigicamMenuWidget
 *
 * 디지캠 메뉴. 좌측 세로 탭 리스트(TabList_Menu)가 ContentSwitcher의 페이지를 고른다.
 * 저장/불러오기 탭은 페이지 대신 GameMenu 스택에 보드 위젯을 올린다.
 * 탭 구성은 C++의 TabDefs에서 관리하고 WBP는 트리만 가진다.
 */
UCLASS()
class GUEST_API UGDigicamMenuWidget : public UGuestActivatableBase
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/** ContentSwitcher 페이지를 바꾸고 탭 활성/비활성 이벤트를 쏜다. BP 호환용으로 남긴다. */
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	void SwitchTab(int32 TabIndex);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeOnActivated() override;

	UFUNCTION()
	void OnTabSelected(FName TabId);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> ContentSwitcher;

	/** 좌측 세로 탭 리스트 (WBP_GuestSideTabList). */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UGuestTabList> TabList_Menu;

	/** 탭 버튼 클래스 (WBP_GuestSideTabButton). */
	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Tab")
	TSubclassOf<UGuestCommonButton> TabButtonClass;

private:
	struct FTabDef
	{
		FName Id;
		FText Label;
		int32 SwitcherIndex;   // -1이면 페이지 없음
		FGameplayTag PushWidgetTag; // 유효하면 GameMenu 스택에 올린다
	};
	TArray<FTabDef> BuildTabDefs() const;
};
