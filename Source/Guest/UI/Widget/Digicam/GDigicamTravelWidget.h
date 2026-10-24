// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GDigicamTabBase.h"
#include "Guest/Data/DataAssets/GSpacetimeTypes.h"
#include "GDigicamTravelWidget.generated.h"

class UPanelWidget;
class UImage;
class UCommonTextBlock;
class UGCoordinateEntryWidget;

/**
 * UGDigicamTravelWidget
 *
 * 디지캠 「이동」 탭. 좌표 목록(Box_Coordinates)에서 한 줄을 고르면 상세 칸이 채워지고,
 * 해금된 좌표면 Btn_Travel(베이스 클래스에서 묶임)이 켜진다.
 * 목록은 탭이 열릴 때마다 다시 만든다 — 진행도에 따라 잠금이 풀리기 때문이다.
 */
UCLASS(Abstract)
class GUEST_API UGDigicamTravelWidget : public UGDigicamTabBase
{
	GENERATED_BODY()

public:
	virtual void OnTabActivated_Implementation() override;

protected:
	virtual void NativeOnInitialized() override;

	void RebuildList();
	void HandleEntryChosen(const FSpacetimeData& Coordinate);

	UFUNCTION()
	void HandleSelectionChanged(const FSpacetimeData& Selected, ESpacetimeSearchResult Result, EDigicamState State);

	void UpdateDetail();

	// 좌표 목록이 들어갈 패널 (VerticalBox 또는 ScrollBox)
	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidget))
	TObjectPtr<UPanelWidget> Box_Coordinates;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_SelectedYear;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_SelectedDate;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_SelectedPlaceName;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_SelectedStatus;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Preview;

	// 목록 한 줄 위젯 (WBP_CoordinateEntry)
	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	TSubclassOf<UGCoordinateEntryWidget> EntryClass;

	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	float EntrySpacing = 4.f;

	// 비워 두면 기본 문구 (이동 가능 / 잠김 / 현재 위치 / 좌표를 고르세요)
	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText StatusReady;

	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText StatusLocked;

	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText StatusCurrent;

	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText StatusNone;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UGCoordinateEntryWidget>> Entries;
};
