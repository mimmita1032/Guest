// Copyright (c) 2026 Anything Left Behind?. 사전에 약속된 저작권 문구. All rights reserved.

#include "GInventorySlotWidget.h"
#include "Components/Image.h"

void UGInventorySlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 칸은 배경일 뿐이고 아이템 그림은 그 위 캔버스에 따로 놓인다.
	// 그림이 지정되지 않은 Image는 흰 사각형으로 그려지므로 숨겨 둔다
	if (Img_Icon)
	{
		Img_Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
}
