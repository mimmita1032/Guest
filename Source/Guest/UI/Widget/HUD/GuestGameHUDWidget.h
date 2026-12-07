// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Guest/UI/Base/GuestActivatableBase.h" 
#include "Guest/Components/GCameraComponent.h"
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

	// --- 뷰파인더 (카메라를 든 동안만 보인다. 전부 없어도 동작한다) ---
	// 아래 위젯들을 담는 묶음. 카메라를 들면 켜고 내리면 끈다
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel_Viewfinder;

	// 줌 배율 (예: x1.4)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Zoom;

	// 지금 프레임에 잡힌 피사체. 셔터를 누르기 전에 무엇이 찍힐지 알려준다
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Subject;

	// 방금 찍은 결과 한 줄 (잠깐 떴다 사라진다)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_ShotResult;

	// 화면 가운데 초점 틀. 평상시에는 흐리게 깔려 있다가 카메라를 들면 또렷해지고,
	// 피사체가 잡히면 색이 바뀐다
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_AFFrame;

	// 평상시 초점 틀 색 (카메라를 내렸을 때)
	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder")
	FLinearColor FocusFrameIdleColor = FLinearColor(0.888f, 0.888f, 0.855f, 0.25f);

	// 셔터 순간 화면을 덮는 흰 막
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Flash;

	// 피사체가 잡혔을 때 / 안 잡혔을 때 Txt_Subject 색
	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder")
	FLinearColor SubjectFoundColor = FLinearColor(1.0f, 0.323f, 0.014f, 1.0f);

	// 잡히긴 했지만 의뢰에는 모자란 상태(Rough)의 색
	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder")
	FLinearColor SubjectRoughColor = FLinearColor(0.888f, 0.888f, 0.855f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder")
	FLinearColor SubjectNoneColor = FLinearColor(0.888f, 0.888f, 0.855f, 0.55f);

	// 플래시가 꺼지는 데 걸리는 시간(초)
	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder", meta = (ClampMin = "0.05"))
	float FlashDuration = 0.25f;

	// 촬영 결과 문구가 떠 있는 시간(초)
	UPROPERTY(EditDefaultsOnly, Category = "Guest|Viewfinder", meta = (ClampMin = "0.1"))
	float ShotResultDuration = 2.0f;

	UFUNCTION()
	void HandlePhotoAimChanged(bool bAiming);

	UFUNCTION()
	void HandlePhotoZoomChanged(float ZoomFactor);

	UFUNCTION()
	void HandleFramedSubjectChanged(FName SubjectID, const FText& DisplayName, EPhotoGrade Grade);

	UFUNCTION()
	void HandleShutterResult(EPhotoShutterResult Result, FName SubjectID, const FText& SubjectName, EPhotoGrade Grade);

	void RefreshFocusFrame();

	bool bViewfinderAiming = false;
	EPhotoGrade FramedGrade = EPhotoGrade::None;
	float FlashAlpha = 0.0f;
	float ShotResultTimer = 0.0f;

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