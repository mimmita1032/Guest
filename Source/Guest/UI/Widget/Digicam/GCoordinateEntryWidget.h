// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Guest/UI/Base/GuestCommonButton.h"
#include "Guest/Data/DataAssets/GSpacetimeTypes.h"
#include "GCoordinateEntryWidget.generated.h"

class UCommonTextBlock;

DECLARE_DELEGATE_OneParam(FOnCoordinateChosen, const FSpacetimeData&);

/**
 * UGCoordinateEntryWidget
 *
 * 이동 탭 목록의 한 줄. 버튼이라 마우스·패드 포커스를 그대로 쓴다.
 * WBP에 같은 이름의 CommonTextBlock을 두면 채워진다 (없으면 무시).
 *  - TXT_Year      연도 (숫자 폰트)
 *  - TXT_Date      날짜 스탬프 2010.05.12
 *  - TXT_PlaceName 장소 이름
 *  - TXT_Status    잠김 / 현재 위치 / (빈칸)
 */
UCLASS(Abstract)
class GUEST_API UGCoordinateEntryWidget : public UGuestCommonButton
{
	GENERATED_BODY()

public:
	void SetCoordinate(const FSpacetimeData& InData, bool bInUnlocked, bool bInCurrent);
	const FSpacetimeData& GetCoordinate() const { return Data; }
	bool IsUnlocked() const { return bUnlocked; }

	FOnCoordinateChosen OnCoordinateChosen;

protected:
	virtual void NativeOnClicked() override;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_Year;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_Date;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_PlaceName;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Travel", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TXT_Status;

	// 비워 두면 "잠김" / "현재 위치"
	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText LockedText;

	UPROPERTY(EditDefaultsOnly, Category = "Digicam|Travel")
	FText CurrentText;

private:
	FSpacetimeData Data;
	bool bUnlocked = false;
	bool bCurrent = false;
};
