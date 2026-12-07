// Copyright (c) 2026 Anything Left Behind?. All rights reserved.


#include "GItemDragDropOperation.h"
#include "GInventoryItemWidget.h"

void UGItemDragDropOperation::Drop_Implementation(const FPointerEvent& PointerEvent)
{
	RestoreSourceWidget();
	Super::Drop_Implementation(PointerEvent);
}

void UGItemDragDropOperation::DragCancelled_Implementation(const FPointerEvent& PointerEvent)
{
	RestoreSourceWidget();
	Super::DragCancelled_Implementation(PointerEvent);
}

void UGItemDragDropOperation::RestoreSourceWidget() const
{
	// 옮기기에 실패하면 인벤토리가 다시 그려지지 않아, 여기서 되돌리지 않으면 반투명한 채로 남는다
	if (UGInventoryItemWidget* Source = SourceWidget.Get())
	{
		Source->RestoreAfterDrag();
	}
}
