// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamPhotoEntryWidget.h"
#include "GPhotoEntryObject.h"
#include "Guest/Utils/GuestBlueprintLibrary.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UGDigicamPhotoEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	CachedEntryObj = Cast<UGPhotoEntryObject>(ListItemObject);
	if (!CachedEntryObj.IsValid()) return;

	const FPhotoData& Photo = CachedEntryObj->PhotoData;

	if (Photo.Snapshot)
	{
		IMG_Thumbnail->SetBrushFromTexture(Photo.Snapshot);
	}

	TXT_Year->SetText(FSpacetimeData::FormatYear(Photo.InGameYear));

	// 장소명은 길이가 제각각이라 목록 칸을 넘긴다 — 잘리는 대신 접히게 한다.
	UGuestBlueprintLibrary::ApplyAutoWrap(TXT_PlaceName, PlaceNameWrapTextAt);
	TXT_PlaceName->SetText(Photo.PlaceName);

	// 목록 위젯은 재활용된다 — 앞서 선택됐던 칸의 테두리가 남지 않게 지금 상태로 맞춘다
	if (WGT_Selected)
	{
		WGT_Selected->SetVisibility(IsListItemSelected() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

void UGDigicamPhotoEntryWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserListEntry::NativeOnItemSelectionChanged(bIsSelected);

	if (WGT_Selected)
	{
		WGT_Selected->SetVisibility(bIsSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}

	if (bIsSelected && CachedEntryObj.IsValid())
	{
		CachedEntryObj->OnSelected.Broadcast(CachedEntryObj->PhotoData);
	}
}
