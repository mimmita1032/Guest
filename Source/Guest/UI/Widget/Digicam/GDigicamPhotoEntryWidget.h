// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "GDigicamPhotoEntryWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UGPhotoEntryObject;

// ListView 아이템 위젯 — WBP에서 이 클래스를 부모로 지정
UCLASS(Abstract)
class GUEST_API UGDigicamPhotoEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	// 선택/해제 시 OnSelected 델리게이트 브로드캐스트
	virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> IMG_Thumbnail;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_Year;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_PlaceName;

	// 선택된 항목에만 켜지는 테두리·바탕 (선택적)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> WGT_Selected;

	/** 장소명 줄바꿈 기준 폭(px). 0이면 부모 슬롯이 준 폭에서 접는다. */
	UPROPERTY(EditAnywhere, Category = "Digicam|Layout", meta = (ClampMin = "0.0"))
	float PlaceNameWrapTextAt = 0.f;

private:
	TWeakObjectPtr<UGPhotoEntryObject> CachedEntryObj;
};
