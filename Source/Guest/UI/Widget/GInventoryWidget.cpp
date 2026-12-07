// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GInventoryWidget.h"
#include "GInventorySlotWidget.h"
#include "GInventoryItemWidget.h"
#include "GEquipSlotWidget.h"
#include "GItemDragDropOperation.h"
#include "GQuickSlotWidget.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/SizeBox.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/Components/CharacterComponents/GItemPlacementComponent.h"
#include "Guest/Items/Definition/GItemDefinition.h"
#include "Guest/Items/Instance/GItemInstance.h"
#include "Guest/Items/Fragments/GItemFragmentInventory.h"
#include "Guest/UI/Subsystems/GuestUISubsystem.h"
#include "Guest/GameplayTags/GuestGameplayTags.h"
#include "Guest/Utils/GLog.h"
#include "Guest/Sound/GuestSoundSubsystem.h"
#include "Guest/Sound/GuestSoundTags.h"

void UGInventoryWidget::SetInventoryComponent(UGInventoryComponent* InComponent)
{
	if (InComponent)
	{
		InventoryComponent = InComponent;
		G_LOG(TEXT("인벤토리 위젯: 컴포넌트 연결 완료"));
	}
}

void UGInventoryWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (!InventoryComponent)
	{
		if (APawn* OwningPawn = GetOwningPlayerPawn())
		{
			if (UGInventoryComponent* InvComp = OwningPawn->FindComponentByClass<UGInventoryComponent>())
			{
				SetInventoryComponent(InvComp);
			}
		}
	}

	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryChanged.AddDynamic(this, &UGInventoryWidget::OnRefreshInventory);
	}

	if (APawn* OwningPawn = GetOwningPlayerPawn())
	{
		if (UGItemPlacementComponent* PlacementComp = OwningPawn->FindComponentByClass<UGItemPlacementComponent>())
		{
			PlacementComp->OnPlacementStateChanged.AddDynamic(this, &UGInventoryWidget::HandlePlacementStateChanged);
		}
	}

	OnRefreshInventory();
}

void UGInventoryWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();

	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryChanged.RemoveDynamic(this, &UGInventoryWidget::OnRefreshInventory);
	}

	if (APawn* OwningPawn = GetOwningPlayerPawn())
	{
		if (UGItemPlacementComponent* PlacementComp = OwningPawn->FindComponentByClass<UGItemPlacementComponent>())
		{
			PlacementComp->OnPlacementStateChanged.RemoveDynamic(this, &UGInventoryWidget::HandlePlacementStateChanged);

			if (PlacementComp->IsPlacementActive())
			{
				PlacementComp->CancelPlacement();
			}
		}
	}

	if (UGuestUISubsystem* UISys = GetUISubsystem())
	{
		UISys->NotifyWidgetDeactivated(GuestGameplayTags::TAG_WidgetStack_GameMenu);
	}
}

FReply UGInventoryWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	FReply Reply = Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);

	if (!bPlacementModeActive) return Reply;

	APawn* OwningPawn = GetOwningPlayerPawn();
	UGItemPlacementComponent* PlacementComp = OwningPawn ? OwningPawn->FindComponentByClass<UGItemPlacementComponent>() : nullptr;
	if (!PlacementComp) return Reply;

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		PlacementComp->ConfirmPlacement();
		return Reply.Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		PlacementComp->CancelPlacement();
		return Reply.Handled();
	}

	return Reply;
}

void UGInventoryWidget::RequestPlaceItem(FInventoryItemHandle Handle)
{
	if (!InventoryComponent) return;

	const UGItemInstance* Instance = InventoryComponent->GetItemByHandle(Handle);
	const UGItemDefinition* ItemDef = Instance ? Instance->GetItemDef() : nullptr;
	if (!ItemDef) return;

	APawn* OwningPawn = GetOwningPlayerPawn();
	UGItemPlacementComponent* PlacementComp = OwningPawn ? OwningPawn->FindComponentByClass<UGItemPlacementComponent>() : nullptr;
	if (!PlacementComp) return;

	PlacementComp->BeginPlacement(ItemDef, Handle);
}

void UGInventoryWidget::HandleItemRightClicked(FInventoryItemHandle Handle, FVector2D ScreenPosition)
{
	if (bPlacementModeActive) return;
	BP_ShowItemContextMenu(Handle, ScreenPosition);
}

void UGInventoryWidget::HandlePlacementStateChanged(bool bActive)
{
	bPlacementModeActive = bActive;
	SetRenderOpacity(bActive ? 0.3f : 1.0f);
	SetVisibility(bActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Visible);

	for (const TObjectPtr<UGInventoryItemWidget>& ItemWidget : SpawnedItemWidgets)
	{
		if (ItemWidget)
		{
			ItemWidget->SetInteractionLocked(bActive);
		}
	}
}

void UGInventoryWidget::NativeDestruct()
{
	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

TOptional<FUIInputConfig> UGInventoryWidget::GetDesiredInputConfig() const
{
	if (const UGuestUISubsystem* UISys = GetUISubsystem())
	{
		return UISys->GetDesiredUIInputConfig();
	}
	return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture);
}

void UGInventoryWidget::OnRefreshInventory()
{
	if (!InventoryComponent || !Grid_Inventory || !SlotWidgetClass || !Canvas_Items || !ItemWidgetClass)
	{
		G_WARN(TEXT("인벤토리 갱신 실패: 패널이나 클래스 설정이 누락되었습니다."));
		return;
	}

	// 1. 기존 위젯 비우기
	Grid_Inventory->ClearChildren();
	Canvas_Items->ClearChildren();
	SpawnedItemWidgets.Reset();

	if (EquipSlot_Helmet) EquipSlot_Helmet->RefreshSlotUI(nullptr);
	if (EquipSlot_Chest)  EquipSlot_Chest->RefreshSlotUI(nullptr);
	if (EquipSlot_Legs)   EquipSlot_Legs->RefreshSlotUI(nullptr);
	if (EquipSlot_Boots)  EquipSlot_Boots->RefreshSlotUI(nullptr);

	// 2. 그리드 배경 슬롯 생성
	const int32 Columns   = InventoryComponent->Columns;
	const int32 Rows      = InventoryComponent->Rows;
	const int32 TotalSlots = Columns * Rows;

	// 아이템은 SlotSize 간격으로 놓이므로 칸도 정확히 SlotSize여야 한다.
	// 칸 위젯이 제 크기를 따로 갖고 있으면 어긋나므로, 여기서 크기를 고정한 상자로 감싼다
	Grid_Inventory->SetSlotPadding(FMargin(0.f));

	for (int32 i = 0; i < TotalSlots; ++i)
	{
		if (UGInventorySlotWidget* NewSlot = CreateWidget<UGInventorySlotWidget>(GetOwningPlayer(), SlotWidgetClass))
		{
			const int32 Row = i / Columns;
			const int32 Col = i % Columns;

			USizeBox* CellBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			CellBox->SetWidthOverride(SlotSize);
			CellBox->SetHeightOverride(SlotSize);
			CellBox->AddChild(NewSlot);

			if (UUniformGridSlot* GridSlot = Grid_Inventory->AddChildToUniformGrid(CellBox, Row, Col))
			{
				GridSlot->SetHorizontalAlignment(HAlign_Fill);
				GridSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
	}

	// [헬퍼 람다] 아이템 위젯 생성
	// RuntimeIcon은 사진처럼 개체마다 그림이 다른 아이템용. 없으면 Icon이 쓰인다
	auto CreateItemWidget = [&](FInventoryItemHandle Handle, FIntPoint Size, TSoftObjectPtr<UTexture2D> Icon,
								UTexture2D* RuntimeIcon = nullptr) -> UGInventoryItemWidget*
	{
		UGInventoryItemWidget* ItemWidget = CreateWidget<UGInventoryItemWidget>(GetOwningPlayer(), ItemWidgetClass);
		if (ItemWidget)
		{
			ItemWidget->InitItem(Handle, Icon, Size, SlotSize, RuntimeIcon);
			ItemWidget->OnItemDroppedOutside.AddDynamic(this, &UGInventoryWidget::HandleItemDroppedOutside);
			ItemWidget->OnItemRightClicked.AddDynamic(this, &UGInventoryWidget::HandleItemRightClicked);
			ItemWidget->SetInteractionLocked(bPlacementModeActive);
			SpawnedItemWidgets.Add(ItemWidget);
		}
		return ItemWidget;
	};

	// 3. 아이템 렌더링 (그리드 및 장비창)
	const TArray<FInventoryItemHandle> Handles = InventoryComponent->GetAllHandles();

	for (const FInventoryItemHandle& Handle : Handles)
	{
		FInventoryItemRenderData RenderData = InventoryComponent->GetItemRenderData(Handle);

		// A. 그리드에 있는 아이템
		if (RenderData.bIsValid && RenderData.Position.X >= 0 && RenderData.Position.Y >= 0)
		{
			// 아이템이 차지한 칸을 채운다. 그림에 투명한 부분이 많아도 어디까지 차 있는지 보인다.
			// 칸 크기 그대로 칠하므로 이웃한 칸끼리 틈 없이 한 덩어리로 이어지고,
			// 칸 단위라서 직사각형이 아닌 아이템이 생겨도 차지한 칸만 칠할 수 있다.
			// 아이템 그림보다 먼저 넣어 그 밑에 깔리게 한다
			for (int32 Y = RenderData.Position.Y; Y < RenderData.Position.Y + RenderData.GridSize.Y; ++Y)
			{
				for (int32 X = RenderData.Position.X; X < RenderData.Position.X + RenderData.GridSize.X; ++X)
				{
					UImage* CellFill = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
					CellFill->SetColorAndOpacity(OccupiedCellTint);
					CellFill->SetVisibility(ESlateVisibility::HitTestInvisible);

					if (UCanvasPanelSlot* FillSlot = Canvas_Items->AddChildToCanvas(CellFill))
					{
						FillSlot->SetAutoSize(false);
						FillSlot->SetPosition(FVector2D(X * SlotSize, Y * SlotSize));
						FillSlot->SetSize(FVector2D(SlotSize, SlotSize));
					}
				}
			}

			if (UGInventoryItemWidget* ItemWidget = CreateItemWidget(Handle, RenderData.GridSize, RenderData.Icon, RenderData.RuntimeIcon))
			{
				if (UCanvasPanelSlot* CanvasSlot = Canvas_Items->AddChildToCanvas(ItemWidget))
				{
					CanvasSlot->SetAutoSize(false);
					CanvasSlot->SetPosition(FVector2D(RenderData.Position.X * SlotSize, RenderData.Position.Y * SlotSize));
					CanvasSlot->SetSize(FVector2D(RenderData.GridSize.X * SlotSize, RenderData.GridSize.Y * SlotSize));
				}
			}
			continue;
		}

		// B. 장비창에 있는 아이템
		UGItemInstance* ItemInst = InventoryComponent->GetItemByHandle(Handle);
		if (!ItemInst) continue;

		TSoftObjectPtr<UTexture2D> EquipIcon;
		if (const UGItemFragmentInventory* InvFrag = ItemInst->FindFragmentByClass<UGItemFragmentInventory>())
		{
			EquipIcon = InvFrag->ItemIcon;
		}

		// 장비 슬롯 크기에 맞게 1x1 사이즈로 생성
		UGInventoryItemWidget* EquipItemWidget = CreateItemWidget(Handle, FIntPoint(1, 1), EquipIcon, RenderData.RuntimeIcon);

		if (InventoryComponent->GetEquippedItem(EEquipSlot::Helmet) == Handle && EquipSlot_Helmet)
			EquipSlot_Helmet->RefreshSlotUI(EquipItemWidget);
		else if (InventoryComponent->GetEquippedItem(EEquipSlot::Chest) == Handle && EquipSlot_Chest)
			EquipSlot_Chest->RefreshSlotUI(EquipItemWidget);
		else if (InventoryComponent->GetEquippedItem(EEquipSlot::Legs) == Handle && EquipSlot_Legs)
			EquipSlot_Legs->RefreshSlotUI(EquipItemWidget);
		else if (InventoryComponent->GetEquippedItem(EEquipSlot::Boots) == Handle && EquipSlot_Boots)
			EquipSlot_Boots->RefreshSlotUI(EquipItemWidget);
	}

	// 4. 퀵슬롯 렌더링
	TArray<UGQuickSlotWidget*> QuickSlotWidgets = { QuickSlot_0, QuickSlot_1, QuickSlot_2, QuickSlot_3 };
	for (int32 i = 0; i < 4; ++i)
	{
		if (UGQuickSlotWidget* QWidget = QuickSlotWidgets[i])
		{
			FInventoryItemHandle QHandle = InventoryComponent->GetQuickSlotItem(i);
			
			if (QHandle.IsValid())
			{
				TSoftObjectPtr<UTexture2D> QIcon = nullptr;
				if (UGItemInstance* QInst = InventoryComponent->GetItemByHandle(QHandle))
				{
					if (const UGItemFragmentInventory* InvFrag = QInst->FindFragmentByClass<UGItemFragmentInventory>())
					{
						QIcon = InvFrag->ItemIcon;
					}
				}

				// ★ 핵심 변경점: 퀵슬롯에도 장비창처럼 1x1 사이즈의 위젯을 직접 생성해서 부착합니다.
				UGInventoryItemWidget* QuickItemWidget = CreateItemWidget(QHandle, FIntPoint(1, 1), QIcon,
					InventoryComponent->GetItemRenderData(QHandle).RuntimeIcon);
				QWidget->RefreshSlotUI(QuickItemWidget);
			}
			else
			{
				// 핸들이 유효하지 않은(비어있는) 경우
				QWidget->RefreshSlotUI(nullptr);
			}
		}
	}

	G_LOG(TEXT("인벤토리 UI 갱신 완료 (장비 및 퀵슬롯 연동): 총 %d칸, 아이템 %d개 배치"), TotalSlots, Handles.Num());
}

void UGInventoryWidget::HandleItemDroppedOutside(FInventoryItemHandle Handle)
{
	if (!Handle.IsValid()) return;
	if (!InventoryComponent) return;

	UGuestSoundSubsystem::PlayUIClick(this, AudioDataAsset);

	InventoryComponent->DropItem(Handle);
}

bool UGInventoryWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

	const UGItemDragDropOperation* DragOp = Cast<UGItemDragDropOperation>(InOperation);
	if (!DragOp || !DragOp->DraggedHandle.IsValid() || !InventoryComponent || !Canvas_Items) return false;

	// 인벤토리 창 안에 놓인 것은 전부 여기서 받는다.
	// 받지 않으면 끌기가 취소된 것으로 처리돼, 칸을 조금만 빗나가도 아이템이 바닥에 버려진다
	const FVector2D CursorInGrid = Canvas_Items->GetCachedGeometry().AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
	MoveItemToNearestCell(DragOp->DraggedHandle, CursorInGrid - DragOp->GrabOffset);
	return true;
}

void UGInventoryWidget::MoveItemToNearestCell(FInventoryItemHandle Handle, FVector2D ItemTopLeftInGrid)
{
	if (SlotSize <= 0.f) return;

	const FIntPoint ItemSize = InventoryComponent->GetItemSize(Handle);
	const FVector2D Wanted   = ItemTopLeftInGrid / SlotSize;   // 칸 단위, 소수 포함
	const FIntPoint MaxCell(InventoryComponent->Columns - ItemSize.X, InventoryComponent->Rows - ItemSize.Y);

	// 격자에서 한 칸 넘게 벗어난 곳(장비 칸 옆 여백 등)에 놓았으면 옮기려던 게 아니다
	if (Wanted.X < -1.f || Wanted.Y < -1.f || Wanted.X > MaxCell.X + 1.f || Wanted.Y > MaxCell.Y + 1.f) return;

	// 보이는 그림에 가장 가까운 칸부터, 막혀 있으면 바로 옆 칸까지 찾아본다
	const FIntPoint Center(
		FMath::Clamp(FMath::RoundToInt32(Wanted.X), 0, FMath::Max(MaxCell.X, 0)),
		FMath::Clamp(FMath::RoundToInt32(Wanted.Y), 0, FMath::Max(MaxCell.Y, 0)));

	bool      bFound = false;
	FIntPoint Best   = Center;
	double    BestDistSq = TNumericLimits<double>::Max();

	for (int32 DY = -1; DY <= 1; ++DY)
	{
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			const FIntPoint Cell(Center.X + DX, Center.Y + DY);
			if (!InventoryComponent->CanMoveItemTo(Handle, Cell.X, Cell.Y)) continue;

			const double DistSq = FVector2D::DistSquared(Wanted, FVector2D(Cell.X, Cell.Y));
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best       = Cell;
				bFound     = true;
			}
		}
	}

	if (!bFound || Best == InventoryComponent->GetItemPosition(Handle)) return;

	if (InventoryComponent->MoveItem(Handle, Best.X, Best.Y))
	{
		UGuestSoundSubsystem::PlayUIClick(this, AudioDataAsset);
	}
}