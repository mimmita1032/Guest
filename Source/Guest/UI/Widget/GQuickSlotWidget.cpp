// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GQuickSlotWidget.h"
#include "GItemDragDropOperation.h"
#include "GInventoryItemWidget.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/Sound/GuestSoundSubsystem.h"
#include "Guest/Sound/GuestSoundTags.h"
#include "Components/OverlaySlot.h"
#include "Components/Overlay.h"

void UGQuickSlotWidget::RefreshSlotUI(UGInventoryItemWidget* ItemWidget)
{
	UGInventoryItemWidget::FillSlotContainer(Overlay_ItemContainer, ItemWidget);
}

bool UGQuickSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

	UGItemDragDropOperation* DragOp = Cast<UGItemDragDropOperation>(InOperation);
	if (!DragOp || !DragOp->DraggedHandle.IsValid()) return false;

	APawn* OwningPawn = GetOwningPlayerPawn();
	if (!OwningPawn) return false;

	UGInventoryComponent* InvComp = OwningPawn->FindComponentByClass<UGInventoryComponent>();
	if (!InvComp) return false;

	// 퀵슬롯 할당 실행
	if (InvComp->AssignQuickSlot(DragOp->DraggedHandle, QuickSlotIndex))
	{
		// 할당 사운드 재생
		UGuestSoundSubsystem::PlayUIClick(this, AudioDataAsset);
		return true;
	}

	return false;
}