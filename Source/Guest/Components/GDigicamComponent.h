// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Guest/Data/DataAssets/GSpacetimeTypes.h"
#include "GDigicamComponent.generated.h"

class UGSpacetimeSubsystem;

// 고른 좌표·판정·상태가 바뀔 때마다 브로드캐스트 — 이동 탭이 구독한다
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDigicamSelectionChanged,
	const FSpacetimeData&, Selected, ESpacetimeSearchResult, Result, EDigicamState, State);

// 이동이 거부됐을 때 (사유 = 고른 좌표의 판정) — UI 연출용
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTravelDenied, ESpacetimeSearchResult, Reason);

/**
 * UGDigicamComponent
 *
 * 라무스의 디지캠. 두 가지 일을 한다.
 *  - 촬영(HandleShutter): 지금 있는 곳을 찍는다. 카메라를 들고 있는 동안(UGCameraComponent::IsAiming)에만.
 *  - 이동(HandleTravel): 이동 탭에서 고른 좌표(SelectedCoordinate)로 현실의 시공간을 건넌다.
 * 좌표는 DT_SpacetimeData의 행이며, 목록(GetListedCoordinates)에서 고른다. 숫자를 맞추는 다이얼은 없다.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GUEST_API UGDigicamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGDigicamComponent();

	// 디지캠 꺼내기 — 고른 좌표의 잠금 상태를 다시 판정한다
	void ActivateDigicam();

	// 디지캠 넣기
	void DeactivateDigicam();

	// 메뉴를 닫고 카메라를 든다 (카메라 탭의 버튼). 이미 들고 있으면 아무 일도 없다
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	void RaiseCamera();

	// 셔터: 지금 있는 곳을 촬영한다 (이동과 무관)
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	void HandleShutter();

	// 이동 실행: 해금된 좌표를 골라 둔 상태(Ready)에서만 동작한다.
	// 셔터와 분리돼 있다 — 사진을 찍는 것과 시공간을 건너는 것은 다른 행위다
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	void HandleTravel();

	// 이동 탭에 보여줄 좌표 목록. bListed 행만, 연/월/일 → 구역 코드 순으로 정렬. 잠긴 좌표도 포함한다
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	TArray<FSpacetimeData> GetListedCoordinates() const;

	// 좌표를 고른다. 잠겨 있어도 고를 수는 있다 (상태는 Browsing에 머문다)
	UFUNCTION(BlueprintCallable, Category = "Digicam")
	void SelectCoordinate(const FSpacetimeData& Coordinate);

	UFUNCTION(BlueprintPure, Category = "Digicam")
	bool HasSelection() const { return bHasSelection; }

	UFUNCTION(BlueprintPure, Category = "Digicam")
	FSpacetimeData GetSelectedCoordinate() const { return SelectedCoordinate; }

	UFUNCTION(BlueprintPure, Category = "Digicam")
	ESpacetimeSearchResult GetSelectionResult() const { return SelectionResult; }

	UFUNCTION(BlueprintPure, Category = "Digicam")
	EDigicamState GetCurrentState() const { return CurrentState; }

	// 지금 이동 버튼을 눌러도 되는가 (Ready + 현재 위치가 아님 + 이동 중 아님)
	UFUNCTION(BlueprintPure, Category = "Digicam")
	bool CanTravel() const;

	// 그 좌표가 스토리 진행도상 열려 있는가
	UFUNCTION(BlueprintPure, Category = "Digicam")
	bool IsCoordinateUnlocked(const FSpacetimeData& Coordinate) const;

	// 그 좌표가 지금 서 있는 곳인가
	UFUNCTION(BlueprintPure, Category = "Digicam")
	bool IsCurrentLocation(const FSpacetimeData& Coordinate) const;

	UPROPERTY(BlueprintAssignable, Category = "Digicam")
	FOnDigicamSelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Digicam")
	FOnTravelDenied OnTravelDenied;

protected:
	// 고른 좌표의 잠금 상태를 다시 판정하고 상태를 갱신한다 (진행도가 올라 열렸을 수 있다)
	void RefreshSelection();
	void BroadcastSelection();

	UGSpacetimeSubsystem* GetSpacetime() const;

	// 오너의 카메라 컴포넌트 (촬영·뷰파인더 제어용)
	class UGCameraComponent* GetCameraComponent() const;

protected:
	UPROPERTY(VisibleInstanceOnly, Category = "Digicam")
	EDigicamState CurrentState = EDigicamState::Inactive;

	// 마지막으로 고른 좌표. 디지캠을 닫았다 열어도 유지된다
	UPROPERTY(VisibleInstanceOnly, Category = "Digicam")
	FSpacetimeData SelectedCoordinate;

	bool bHasSelection = false;
	ESpacetimeSearchResult SelectionResult = ESpacetimeSearchResult::NoMatch;

private:
	// RaiseCamera가 메뉴가 걷히기를 기다리는 동안 도는 타이머
	void TryRaiseCamera();

	FTimerHandle RaiseCameraTimer;
	int32 RaiseCameraTries = 0;
};
