// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamTravelWidget.h"

#include "CommonTextBlock.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/VerticalBoxSlot.h"
#include "GCoordinateEntryWidget.h"
#include "Guest/Components/GDigicamComponent.h"
#include "Guest/UI/Base/GuestCommonButton.h"

#define LOCTEXT_NAMESPACE "DigicamTravel"

void UGDigicamTravelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (UGDigicamComponent* Digicam = GetDigicam())
	{
		Digicam->OnSelectionChanged.AddDynamic(this, &ThisClass::HandleSelectionChanged);
	}
}

void UGDigicamTravelWidget::OnTabActivated_Implementation()
{
	Super::OnTabActivated_Implementation();
	RebuildList();
	UpdateDetail();
}

void UGDigicamTravelWidget::RebuildList()
{
	if (!Box_Coordinates) return;

	Box_Coordinates->ClearChildren();
	Entries.Reset();

	UGDigicamComponent* Digicam = GetDigicam();
	if (!Digicam || !EntryClass) return;

	const FSpacetimeData Selected = Digicam->GetSelectedCoordinate();
	const bool bHasSelection = Digicam->HasSelection();
	UGCoordinateEntryWidget* FirstUnlocked = nullptr;
	UGCoordinateEntryWidget* CurrentEntry = nullptr;
	bool bSelectionListed = false;

	for (const FSpacetimeData& Row : Digicam->GetListedCoordinates())
	{
		UGCoordinateEntryWidget* Entry = CreateWidget<UGCoordinateEntryWidget>(this, EntryClass);
		if (!Entry) continue;

		const bool bUnlocked = Digicam->IsCoordinateUnlocked(Row);
		const bool bCurrent = Digicam->IsCurrentLocation(Row);
		Entry->SetCoordinate(Row, bUnlocked, bCurrent);
		Entry->OnCoordinateChosen.BindUObject(this, &ThisClass::HandleEntryChosen);
		Entry->SetIsSelectable(true);

		UPanelSlot* PanelSlot = Box_Coordinates->AddChild(Entry);
		const FMargin Pad(0.f, 0.f, 0.f, EntrySpacing);
		if (UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(PanelSlot))
		{
			VSlot->SetPadding(Pad);
			VSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		else if (UScrollBoxSlot* SSlot = Cast<UScrollBoxSlot>(PanelSlot))
		{
			SSlot->SetPadding(Pad);
			SSlot->SetHorizontalAlignment(HAlign_Fill);
		}

		Entries.Add(Entry);
		if (bCurrent)
		{
			CurrentEntry = Entry;
		}
		if (!FirstUnlocked && bUnlocked && !bCurrent)
		{
			FirstUnlocked = Entry;
		}
		if (bHasSelection && Row.IsSameCoordinate(Selected))
		{
			bSelectionListed = true;
			Entry->SetIsSelected(true, false);
		}
	}

	// 고른 좌표가 없으면 갈 수 있는 첫 좌표를 미리 골라 둔다 — 패드에서 바로 이동할 수 있게
	// 갈 곳이 하나도 없으면 지금 서 있는 좌표라도 보여 준다 (상세 칸이 비지 않게, 이동 버튼은 꺼진다)
	UGCoordinateEntryWidget* DefaultEntry = FirstUnlocked ? FirstUnlocked : CurrentEntry;
	if (!bSelectionListed && DefaultEntry)
	{
		Digicam->SelectCoordinate(DefaultEntry->GetCoordinate());
	}
}

void UGDigicamTravelWidget::HandleEntryChosen(const FSpacetimeData& Coordinate)
{
	if (UGDigicamComponent* Digicam = GetDigicam())
	{
		Digicam->SelectCoordinate(Coordinate);
	}
}

void UGDigicamTravelWidget::HandleSelectionChanged(const FSpacetimeData& Selected, ESpacetimeSearchResult Result, EDigicamState State)
{
	for (UGCoordinateEntryWidget* Entry : Entries)
	{
		if (Entry)
		{
			Entry->SetIsSelected(Entry->GetCoordinate().IsSameCoordinate(Selected), false);
		}
	}
	UpdateDetail();
}

void UGDigicamTravelWidget::UpdateDetail()
{
	UGDigicamComponent* Digicam = GetDigicam();
	const bool bHas = Digicam && Digicam->HasSelection();
	const FSpacetimeData Sel = bHas ? Digicam->GetSelectedCoordinate() : FSpacetimeData();

	if (TXT_SelectedYear)
	{
		TXT_SelectedYear->SetText(bHas ? Sel.GetYearText() : FText::GetEmpty());
	}
	if (TXT_SelectedDate)
	{
		TXT_SelectedDate->SetText(bHas ? Sel.GetDateText() : FText::GetEmpty());
	}
	if (TXT_SelectedPlaceName)
	{
		const FText None = StatusNone.IsEmpty() ? LOCTEXT("None", "좌표를 고르세요") : StatusNone;
		TXT_SelectedPlaceName->SetText(bHas ? Sel.PlaceName : None);
	}

	if (TXT_SelectedStatus)
	{
		FText Status;
		if (bHas)
		{
			if (Digicam->IsCurrentLocation(Sel))
			{
				Status = StatusCurrent.IsEmpty() ? LOCTEXT("Current", "현재 위치") : StatusCurrent;
			}
			else if (Digicam->GetSelectionResult() == ESpacetimeSearchResult::Found)
			{
				Status = StatusReady.IsEmpty() ? LOCTEXT("Ready", "이동 가능") : StatusReady;
			}
			else
			{
				Status = StatusLocked.IsEmpty() ? LOCTEXT("Locked", "잠김") : StatusLocked;
			}
		}
		TXT_SelectedStatus->SetText(Status);
	}

	if (Img_Preview)
	{
		if (bHas && !Sel.PreviewTexture.IsNull())
		{
			Img_Preview->SetBrushFromSoftTexture(Sel.PreviewTexture, false);
			Img_Preview->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_Preview->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (Btn_Travel)
	{
		Btn_Travel->SetIsEnabled(Digicam && Digicam->CanTravel());
	}
}

#undef LOCTEXT_NAMESPACE
