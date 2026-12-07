// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GCoordinateEntryWidget.h"

#include "CommonTextBlock.h"

#define LOCTEXT_NAMESPACE "DigicamTravel"

void UGCoordinateEntryWidget::SetCoordinate(const FSpacetimeData& InData, bool bInUnlocked, bool bInCurrent)
{
	Data = InData;
	bUnlocked = bInUnlocked;
	bCurrent = bInCurrent;

	if (TXT_Year)      TXT_Year->SetText(Data.GetYearText());
	if (TXT_Date)      TXT_Date->SetText(Data.GetDateText());
	if (TXT_PlaceName) TXT_PlaceName->SetText(Data.PlaceName);
	if (TXT_Status)
	{
		FText Status;
		if (!bUnlocked)
		{
			Status = LockedText.IsEmpty() ? LOCTEXT("Locked", "잠김") : LockedText;
		}
		else if (bCurrent)
		{
			Status = CurrentText.IsEmpty() ? LOCTEXT("Current", "현재 위치") : CurrentText;
		}
		TXT_Status->SetText(Status);
		TXT_Status->SetVisibility(Status.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	// 잠긴 좌표는 보이기만 한다 — 고를 수 없고 포커스도 건너뛴다
	SetIsInteractionEnabled(bUnlocked);
}

void UGCoordinateEntryWidget::NativeOnClicked()
{
	Super::NativeOnClicked();
	OnCoordinateChosen.ExecuteIfBound(Data);
}

#undef LOCTEXT_NAMESPACE
