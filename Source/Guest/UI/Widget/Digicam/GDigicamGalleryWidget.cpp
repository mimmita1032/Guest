// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamGalleryWidget.h"
#include "GPhotoEntryObject.h"
#include "Components/ListView.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Guest/UI/Subsystems/GPhotoLibrarySubsystem.h"
#include "Guest/Utils/GuestBlueprintLibrary.h"

void UGDigicamGalleryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 서브시스템 구독 (최초 1회)
	if (UGPhotoLibrarySubsystem* PhotoLib = GetPhotoLibrary())
	{
		PhotoLib->OnPhotoAdded.AddDynamic(this, &UGDigicamGalleryWidget::OnPhotoTaken);
	}

	// 장소명만 가변 길이다 — 연도/날짜는 형식이 고정이라 접을 필요가 없다.
	UGuestBlueprintLibrary::ApplyAutoWrap(TXT_SelectedPlaceName, PlaceNameWrapTextAt);
}

void UGDigicamGalleryWidget::OnTabActivated_Implementation()
{
	RefreshPhotoList();
}

void UGDigicamGalleryWidget::RefreshPhotoList()
{
	LV_Photos->ClearListItems();

	UGPhotoLibrarySubsystem* PhotoLib = GetPhotoLibrary();
	if (!PhotoLib)
	{
		ShowEmptyState();
		return;
	}

	// 인벤토리를 훑어 만들어진 목록이므로 값으로 받는다
	const TArray<FPhotoData> Photos = PhotoLib->GetPhotos();
	if (Photos.IsEmpty())
	{
		ShowEmptyState();
		return;
	}

	// 방금 찍은 것이 맨 위에 오도록 최신순으로 넣는다 (GetPhotos는 오래된 것부터 준다)
	for (int32 Index = Photos.Num() - 1; Index >= 0; --Index)
	{
		UGPhotoEntryObject* EntryObj = NewObject<UGPhotoEntryObject>(this);
		EntryObj->PhotoData = Photos[Index];
		EntryObj->OnSelected.AddUObject(this, &UGDigicamGalleryWidget::OnPhotoEntrySelected);
		LV_Photos->AddItem(EntryObj);
	}

	RefreshCount();

	// 가장 최근 사진 선택
	LV_Photos->SetSelectedItem(LV_Photos->GetItemAt(0));
	LV_Photos->ScrollToTop();
}

void UGDigicamGalleryWidget::ShowPhotoDetail(const FPhotoData& Photo)
{
	if (WGT_EmptyHint)
	{
		WGT_EmptyHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (WGT_Detail)
	{
		WGT_Detail->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	IMG_SelectedPhoto->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (TXT_SelectedYear) TXT_SelectedYear->SetVisibility(ESlateVisibility::HitTestInvisible);
	TXT_SelectedPlaceName->SetVisibility(ESlateVisibility::HitTestInvisible);
	TXT_SelectedDate->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (Photo.Snapshot)
	{
		IMG_SelectedPhoto->SetBrushFromTexture(Photo.Snapshot);
	}

	if (TXT_SelectedYear) TXT_SelectedYear->SetText(FSpacetimeData::FormatYear(Photo.InGameYear));
	TXT_SelectedPlaceName->SetText(Photo.PlaceName);
	TXT_SelectedDate->SetText(Photo.StoryDate);

	if (TXT_SelectedSubject)
	{
		if (Photo.SubjectID.IsNone())
		{
			TXT_SelectedSubject->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			const FText Name = Photo.SubjectName.IsEmpty()
				? NSLOCTEXT("GuestGallery", "SubjectUnnamed", "피사체") : Photo.SubjectName;

			FText Line = Name;
			switch (Photo.Grade)
			{
			case EPhotoGrade::Great:
				Line = FText::Format(NSLOCTEXT("GuestGallery", "SubjectGreat", "{0}  ·  잘 찍힘"), Name);
				break;
			case EPhotoGrade::Good:
				Line = FText::Format(NSLOCTEXT("GuestGallery", "SubjectGood", "{0}  ·  괜찮음"), Name);
				break;
			case EPhotoGrade::Rough:
				Line = FText::Format(NSLOCTEXT("GuestGallery", "SubjectRough", "{0}  ·  흐릿함"), Name);
				break;
			default:
				break; // 등급이 없던 시절의 사진 — 이름만
			}
			TXT_SelectedSubject->SetText(Line);
			TXT_SelectedSubject->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

void UGDigicamGalleryWidget::RefreshCount()
{
	if (TXT_Count)
	{
		TXT_Count->SetText(FText::Format(NSLOCTEXT("GuestGallery", "PhotoCount", "{0}장"), FText::AsNumber(LV_Photos->GetNumItems())));
	}
}

void UGDigicamGalleryWidget::ShowEmptyState()
{
	RefreshCount();
	if (WGT_Detail)
	{
		WGT_Detail->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TXT_SelectedSubject)
	{
		TXT_SelectedSubject->SetVisibility(ESlateVisibility::Collapsed);
	}
	IMG_SelectedPhoto->SetVisibility(ESlateVisibility::Collapsed);
	if (TXT_SelectedYear) TXT_SelectedYear->SetVisibility(ESlateVisibility::Collapsed);
	TXT_SelectedPlaceName->SetVisibility(ESlateVisibility::Collapsed);
	TXT_SelectedDate->SetVisibility(ESlateVisibility::Collapsed);

	if (WGT_EmptyHint)
	{
		WGT_EmptyHint->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

UGPhotoLibrarySubsystem* UGDigicamGalleryWidget::GetPhotoLibrary() const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return nullptr;

	return GI->GetSubsystem<UGPhotoLibrarySubsystem>();
}

void UGDigicamGalleryWidget::OnPhotoTaken(const FPhotoData& Photo)
{
	// 목록 위젯은 맨 앞에 끼워 넣을 수 없다. 최신순을 지키려면 다시 채운다 —
	// 사진은 카메라를 든 채로만 찍히므로 이 화면이 떠 있는 동안 불릴 일은 사실상 없다.
	RefreshPhotoList();
}

void UGDigicamGalleryWidget::OnPhotoEntrySelected(const FPhotoData& Photo)
{
	ShowPhotoDetail(Photo);
}
