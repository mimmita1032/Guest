// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GInventoryItemWidget.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GItemDragDropOperation.h"
#include "Guest/Utils/GLog.h"
#include "Guest/Sound/GuestSoundSubsystem.h"
#include "Guest/Sound/GuestSoundTags.h"

void UGInventoryItemWidget::InitItem(FInventoryItemHandle InHandle, TSoftObjectPtr<UTexture2D> InIcon,
                                     FIntPoint InGridSize, float InSlotSize, UTexture2D* InRuntimeIcon)
{
	ItemHandle        = InHandle;
	CachedIcon        = InIcon;
	CachedGridSize    = InGridSize;
	CachedSlotSize    = InSlotSize;
	CachedRuntimeIcon = InRuntimeIcon;

	if (Img_ItemIcon)
	{
		// 개체별 아이콘이 우선 — 사진은 찍힌 장면이 그대로 아이콘이 된다
		if (CachedRuntimeIcon)
		{
			Img_ItemIcon->SetBrushFromTexture(CachedRuntimeIcon);
		}
		else if (UTexture2D* Icon = CachedIcon.LoadSynchronous())
		{
			Img_ItemIcon->SetBrushFromTexture(Icon);
		}
	}
}

FReply UGInventoryItemWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	FReply Reply = Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	if (bInteractionLocked) return Reply;

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (ItemHandle.IsValid())
		{
			OnItemRightClicked.Broadcast(ItemHandle, InMouseEvent.GetScreenSpacePosition());
		}
		return Reply.Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return Reply.Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
	}

	return Reply;
}

void UGInventoryItemWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (!ItemHandle.IsValid() || bInteractionLocked) return;

	// 사운드: 아이템을 클릭해서 집어들 때 (드래그 시작)
	UGuestSoundSubsystem::PlayUIClick(this, AudioDataAsset);

	UGInventoryItemWidget* DragVisual = CreateWidget<UGInventoryItemWidget>(GetOwningPlayer(), GetClass());
	if (!DragVisual) return;

	DragVisual->InitItem(ItemHandle, CachedIcon, CachedGridSize, CachedSlotSize, CachedRuntimeIcon);

	if (USizeBox* VisualRoot = Cast<USizeBox>(DragVisual->GetRootWidget()))
	{
		VisualRoot->SetWidthOverride(CachedGridSize.X * CachedSlotSize);
		VisualRoot->SetHeightOverride(CachedGridSize.Y * CachedSlotSize);
	}

	UGItemDragDropOperation* DragOp = NewObject<UGItemDragDropOperation>();
	DragOp->DraggedHandle     = ItemHandle;
	DragOp->DefaultDragVisual = DragVisual;
	DragOp->Pivot             = EDragPivot::MouseDown;
	DragOp->SourceWidget      = this;

	// 잡은 지점을 위젯 안 비율로 구한 뒤 칸 크기 기준 픽셀로 바꾼다.
	// 장비 칸·퀵슬롯에서는 위젯이 아이템 실제 크기와 다르게 그려지기 때문이다
	const FVector2D LocalMousePos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D LocalSize     = InGeometry.GetLocalSize();
	const FVector2D ItemPixelSize(CachedGridSize.X * CachedSlotSize, CachedGridSize.Y * CachedSlotSize);
	if (LocalSize.X > 0.f && LocalSize.Y > 0.f)
	{
		DragOp->GrabOffset = LocalMousePos / LocalSize * ItemPixelSize;
	}

	OutOperation = DragOp;

	SetRenderOpacity(0.3f);
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	G_LOG(TEXT("아이템 드래그 시작"));
}

void UGInventoryItemWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);

	// 끌기는 창 밖에 놓았을 때도, Esc로 그만뒀을 때도 취소로 들어온다.
	// 버튼을 아직 누르고 있으면 놓은 게 아니라 그만둔 것이므로 버리지 않는다
	if (FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton))
	{
		G_LOG(TEXT("아이템 끌기 취소: 제자리로 되돌림"));
		return;
	}

	if (UGItemDragDropOperation* DragOp = Cast<UGItemDragDropOperation>(InOperation))
	{
		if (DragOp->DraggedHandle.IsValid())
		{
			// InventoryComponent에 직접 접근하지 않고 델리게이트로 위임
			// InventoryWidget이 구독해서 DropItem 호출
			OnItemDroppedOutside.Broadcast(DragOp->DraggedHandle);
			G_LOG(TEXT("인벤토리 외부 드롭: OnItemDroppedOutside Broadcast"));
		}
	}
}

void UGInventoryItemWidget::RestoreAfterDrag()
{
	SetRenderOpacity(1.0f);
	SetVisibility(ESlateVisibility::Visible);
}

void UGInventoryItemWidget::FillSlotContainer(UOverlay* Container, UGInventoryItemWidget* ItemWidget)
{
	if (!Container) return;

	Container->ClearChildren();
	if (!ItemWidget) return;

	if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(Container->AddChild(ItemWidget)))
	{
		// 아이템 위젯이 슬롯 크기에 꽉 차도록 확장
		OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
		OverlaySlot->SetVerticalAlignment(VAlign_Fill);
	}
}
