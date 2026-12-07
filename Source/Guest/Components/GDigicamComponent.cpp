// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamComponent.h"

#include "Guest/Data/DataAssets/GSpacetimeTypes.h"
#include "Guest/Subsystem/GSpacetimeSubsystem.h"
#include "Guest/Components/GCameraComponent.h"
#include "Guest/GameplayTags/GuestGameplayTags.h"
#include "Guest/UI/Subsystems/GuestUISubsystem.h"
#include "Guest/Utils/GLog.h"

UGDigicamComponent::UGDigicamComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UGSpacetimeSubsystem* UGDigicamComponent::GetSpacetime() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UGSpacetimeSubsystem>() : nullptr;
}

UGCameraComponent* UGDigicamComponent::GetCameraComponent() const
{
	AActor* Owner = GetOwner();
	return Owner ? Owner->FindComponentByClass<UGCameraComponent>() : nullptr;
}

void UGDigicamComponent::ActivateDigicam()
{
	// 닫혀 있는 동안 진행도가 올라 고른 좌표가 열렸을 수 있다
	CurrentState = EDigicamState::Browsing;
	RefreshSelection();
	G_LOG(TEXT("디지캠 활성화"));
}

void UGDigicamComponent::DeactivateDigicam()
{
	CurrentState = EDigicamState::Inactive;

	G_LOG(TEXT("디지캠 비활성화"));
}

TArray<FSpacetimeData> UGDigicamComponent::GetListedCoordinates() const
{
	TArray<FSpacetimeData> Result;
	if (const UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime())
	{
		SpacetimeSS->GetAllCoordinates(Result);
	}

	Result.RemoveAll([](const FSpacetimeData& Row) { return !Row.bListed; });
	Result.Sort([](const FSpacetimeData& A, const FSpacetimeData& B)
	{
		if (A.TargetYear != B.TargetYear) return A.TargetYear < B.TargetYear;
		if (A.Month != B.Month) return A.Month < B.Month;
		if (A.Day != B.Day) return A.Day < B.Day;
		return A.AreaCode < B.AreaCode;
	});
	return Result;
}

void UGDigicamComponent::SelectCoordinate(const FSpacetimeData& Coordinate)
{
	SelectedCoordinate = Coordinate;
	bHasSelection = true;
	RefreshSelection();
}

bool UGDigicamComponent::IsCoordinateUnlocked(const FSpacetimeData& Coordinate) const
{
	const UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime();
	return SpacetimeSS && SpacetimeSS->IsSpacetimeUnlocked(Coordinate);
}

bool UGDigicamComponent::IsCurrentLocation(const FSpacetimeData& Coordinate) const
{
	const UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime();
	return SpacetimeSS && SpacetimeSS->HasCurrentLocation()
		&& SpacetimeSS->GetCurrentLocation().IsSameCoordinate(Coordinate);
}

bool UGDigicamComponent::CanTravel() const
{
	const UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime();
	return CurrentState == EDigicamState::Ready
		&& SpacetimeSS && !SpacetimeSS->IsTravelInProgress()
		&& !IsCurrentLocation(SelectedCoordinate);
}

void UGDigicamComponent::RefreshSelection()
{
	SelectionResult = ESpacetimeSearchResult::NoMatch;
	if (bHasSelection)
	{
		if (const UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime())
		{
			FSpacetimeData Latest;
			SelectionResult = SpacetimeSS->SearchSpacetime(SelectedCoordinate.TargetYear, SelectedCoordinate.AreaCode, Latest);
			if (SelectionResult != ESpacetimeSearchResult::NoMatch)
			{
				// DT 행이 바뀌었을 수 있으니 최신 값으로 갈아끼운다
				SelectedCoordinate = Latest;
			}
		}
	}

	// 디지캠을 넣은 상태에서는 판정만 갱신하고 Inactive를 유지한다
	if (CurrentState != EDigicamState::Inactive)
	{
		CurrentState = SelectionResult == ESpacetimeSearchResult::Found ? EDigicamState::Ready : EDigicamState::Browsing;
	}

	BroadcastSelection();
}

void UGDigicamComponent::BroadcastSelection()
{
	OnSelectionChanged.Broadcast(SelectedCoordinate, SelectionResult, CurrentState);
}

void UGDigicamComponent::RaiseCamera()
{
	UGCameraComponent* CamComp = GetCameraComponent();
	if (!CamComp) return;

	if (UGuestUISubsystem* UISys = UGuestUISubsystem::Get(this))
	{
		UISys->ClearStack(GuestGameplayTags::TAG_WidgetStack_GameMenu);
	}
	DeactivateDigicam();

	// 메뉴는 닫히는 전환이 끝나야 스택에서 빠진다. 그 전에 들면 "화면이 열려 있다"로 읽혀
	// 캐릭터가 곧바로 카메라를 내려 버리므로, 메뉴가 완전히 걷힌 뒤에 든다.
	RaiseCameraTries = 0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RaiseCameraTimer, this, &UGDigicamComponent::TryRaiseCamera, 0.05f, true);
	}
}

void UGDigicamComponent::TryRaiseCamera()
{
	const UGuestUISubsystem* UISys = UGuestUISubsystem::Get(this);
	const bool bScreenOpen = UISys && UISys->IsAnyScreenOpen();

	// 1초가 지나도 화면이 남아 있으면 다른 화면(대화 등)이 뜬 것이다 — 들지 않는다
	if (bScreenOpen && ++RaiseCameraTries < 20)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RaiseCameraTimer);
	}

	if (!bScreenOpen)
	{
		if (UGCameraComponent* CamComp = GetCameraComponent())
		{
			CamComp->BeginAim();
		}
	}
}

void UGDigicamComponent::HandleShutter()
{
	// 셔터는 오직 촬영만 한다. 이동은 HandleTravel의 몫이다.
	// 찍히는 것은 "지금 눈앞의 장면"이고, 사진에 박히는 장소·연도도 "지금 있는 좌표"다.
	UGCameraComponent* CamComp = GetCameraComponent();
	if (!CamComp)
	{
		G_WARN(TEXT("디지캠: 카메라 컴포넌트를 찾을 수 없어 촬영할 수 없습니다."));
		return;
	}

	// 카메라를 들고 있을 때만 찍는다. 셔터 입력(좌클릭)은 메뉴가 떠 있어도 게임으로 들어오므로,
	// 여기서 걸러 주지 않으면 메뉴의 아무 곳이나 누를 때마다 사진이 찍힌다.
	if (!CamComp->CanShoot())
	{
		return;
	}

	UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime();

	// 이동 페이드 중에는 화면이 이미 걷히는 중이라 의미 있는 사진이 나오지 않는다
	if (SpacetimeSS && SpacetimeSS->IsTravelInProgress())
	{
		return;
	}

	// 시작 레벨처럼 PostLoadMap 훅을 놓쳤을 수 있는 경우를 위해 여기서 한 번 더 확정을 시도한다
	if (SpacetimeSS)
	{
		SpacetimeSS->EnsureCurrentLocation();
	}

	FPhotoData Meta;
	FName PlaceSubjectID = NAME_None;
	if (SpacetimeSS && SpacetimeSS->HasCurrentLocation())
	{
		const FSpacetimeData Here = SpacetimeSS->GetCurrentLocation();
		Meta.InGameYear = Here.TargetYear;
		Meta.PlaceName  = Here.PlaceName;
		Meta.AreaCode   = Here.AreaCode;
		Meta.StoryDate  = Here.GetDateText();
		PlaceSubjectID  = Here.PhotoSubjectID;
	}
	else
	{
		// 좌표 미확정 — 기본값을 베껴 넣으면 사진에 엉뚱한 연도(FSpacetimeData의 기본값 2010)가
		// 박힌다. 차라리 비워 두는 편이 정직하다.
		G_WARN(TEXT("디지캠: 현재 좌표가 확정되지 않아 사진에 장소 정보를 남기지 못합니다. "
			"이 레벨의 행이 DT_SpacetimeData에 있는지 확인하세요."));
	}

	// "무엇을 찍었는가"는 좌표가 아니라 프레임에서 나온다.
	// 한 레벨에 찍을 것이 여럿이면 좌표만으로는 구별할 수 없기 때문이다.
	// 셔터 직전에 판정해야 뷰파인더에 담긴 그림과 결과가 어긋나지 않는다.
	CamComp->ResolveShot(PlaceSubjectID, Meta);

	// 거절 사유(피사체 없음·공간 부족)는 카메라가 OnShutterResult로 알린다
	CamComp->TakePhoto(Meta);
}

void UGDigicamComponent::HandleTravel()
{
	UGSpacetimeSubsystem* SpacetimeSS = GetSpacetime();

	if (!SpacetimeSS || !CanTravel())
	{
		G_WARN(TEXT("디지캠: 이동 불가 — 좌표를 고르지 않았거나 잠겨 있거나, 이미 그곳이거나, 이동 중입니다."));
		OnTravelDenied.Broadcast(SelectionResult);
		return;
	}

	G_LOG(TEXT("시공간 이동: %s (%s)"), *SelectedCoordinate.PlaceName.ToString(), *SelectedCoordinate.GetDateText().ToString());
	SpacetimeSS->ExecuteTravel(SelectedCoordinate);
}
