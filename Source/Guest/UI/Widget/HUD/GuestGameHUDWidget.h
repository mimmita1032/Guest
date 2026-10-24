// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Guest/UI/Base/GuestActivatableBase.h" 
#include "GuestGameHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;

UCLASS()
class GUEST_API UGuestGameHUDWidget : public UGuestActivatableBase 
{
	GENERATED_BODY()

public:
	// 체력 UI 업데이트 함수
	UFUNCTION(BlueprintCallable, Category = "Guest|UI")
	void UpdateHealthUI(float CurrentHealth, float MaxHealth);

	// 배터리(에너지) UI 업데이트 함수
	UFUNCTION(BlueprintCallable, Category = "Guest|UI")
	void UpdateBatteryUI(float CurrentBattery, float MaxBattery);

	// 인벤토리 퀵슬롯 UI 갱신 함수
	UFUNCTION()
	void UpdateQuickSlotsUI();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 디지캠 액정 표시: 현재 좌표 날짜 + 게임 시계 (예: 2010.05.12 09:00)
	void UpdateStamp();

	// 게임 시계가 바뀔 때 (GSpacetimeSubsystem::OnTimeChanged)
	UFUNCTION()
	void HandleTimeChanged(float CurrentHour);
    
protected:
	// --- UI 컴포넌트 바인딩 ---
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> PB_Health;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Health;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> PB_Battery;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Battery;

	// --- 액정 표시 (없으면 무시) ---
	// 날짜 스탬프: 현재 좌표의 날짜 + 게임 시계
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Stamp;

	// REC 타이머: 이번 플레이 세션 경과 시간
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Timer;

	// 마지막으로 표시한 분/초 — 같은 값이면 SetText를 건너뛴다
	int32 LastStampMinute = -1;
	int32 LastTimerSecond = -1;

	// --- 퀵슬롯 이미지 바인딩 (4칸으로 복구) ---
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_QuickSlot_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_QuickSlot_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_QuickSlot_2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_QuickSlot_3;
};