// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GInventorySlotWidget.generated.h"

class UImage;

// 인벤토리 격자의 칸 배경. 아이템 그림과 끌어 놓기는 UGInventoryWidget이 맡는다.
// 아이템이 차지한 칸은 옅게 채워서 빈 칸과 구분한다
UCLASS(Abstract)
class GUEST_API UGInventorySlotWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	// 이 칸을 아이템이 차지하고 있는지 표시한다
	void SetOccupied(bool bOccupied);

protected:
	// 차지된 칸을 채우는 색. 아이템 그림 밑에 깔린다
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	FLinearColor OccupiedTint = FLinearColor(0.888f, 0.888f, 0.855f, 0.26f);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Icon;

	virtual void NativeConstruct() override;

private:
	bool bIsOccupied = false;
};