// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonTabListWidgetBase.h"
#include "GuestTabList.generated.h"

class UHorizontalBox;
class UVerticalBox;

/**
 * UGuestTabList
 *
 * 탭 버튼을 가로(HBox_Tabs) 또는 세로(VBox_Tabs) 상자에 자동으로 넣는 탭 리스트.
 * WBP에는 둘 중 하나만 두면 된다. 옵션 화면은 가로, 디지캠 메뉴는 세로.
 * 탭 라벨은 TabLabels(탭 ID → 표시 텍스트)에서 찾고, 없으면 ID를 그대로 쓴다.
 */
UCLASS()
class GUEST_API UGuestTabList : public UCommonTabListWidgetBase
{
	GENERATED_BODY()

public:
	/** 탭 ID에 표시할 라벨을 등록한다. RegisterTab 전에 불러야 생성 시점에 반영된다. */
	UFUNCTION(BlueprintCallable, Category = "Guest|Tab")
	void SetTabLabel(FName TabNameID, const FText& Label);

protected:
	/** 가로 배치용 상자 (옵션 화면). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> HBox_Tabs;

	/** 세로 배치용 상자 (디지캠 메뉴). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> VBox_Tabs;

	/** 탭 ID → 라벨. 디테일 패널에서도 채울 수 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guest|Tab")
	TMap<FName, FText> TabLabels;

	virtual void HandleTabCreation_Implementation(FName TabNameID, UCommonButtonBase* TabButton) override;
};
