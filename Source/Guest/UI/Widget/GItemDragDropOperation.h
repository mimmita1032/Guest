// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Guest/Items/Instance/GItemInstance.h"
#include "GItemDragDropOperation.generated.h"

class UGInventoryItemWidget;

UCLASS()
class GUEST_API UGItemDragDropOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	// 드래그 중인 아이템 핸들
	UPROPERTY(BlueprintReadOnly, Category = "Inventory|DragDrop")
	FInventoryItemHandle DraggedHandle;

	// 아이템 좌상단에서 잡은 지점까지의 거리. 인벤토리 칸 크기 기준 픽셀이라
	// 장비 칸이나 퀵슬롯에서 집어도 같은 단위로 계산된다
	UPROPERTY(BlueprintReadOnly, Category = "Inventory|DragDrop")
	FVector2D GrabOffset = FVector2D::ZeroVector;

	// 끌기 시작한 위젯. 끌기가 어떻게 끝나든 반투명 상태를 되돌려 주기 위해 기억한다
	TWeakObjectPtr<UGInventoryItemWidget> SourceWidget;

protected:
	virtual void Drop_Implementation(const FPointerEvent& PointerEvent) override;
	virtual void DragCancelled_Implementation(const FPointerEvent& PointerEvent) override;

private:
	void RestoreSourceWidget() const;
};
