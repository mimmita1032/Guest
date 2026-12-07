// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GInventorySlotWidget.generated.h"

class UImage;

// 인벤토리 격자의 칸 배경. 아이템 그림, 차지한 칸 표시, 끌어 놓기는 UGInventoryWidget이 맡는다
UCLASS(Abstract)
class GUEST_API UGInventorySlotWidget : public UCommonUserWidget
{
	GENERATED_BODY()

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Icon;

	virtual void NativeConstruct() override;
};