// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "GSpacetimeTypes.generated.h"

// 디지캠 작동 상태
UENUM(BlueprintType)
enum class EDigicamState : uint8
{
	Inactive,   // 디지캠을 꺼내지 않음
	Browsing,   // 좌표 목록을 보는 중 — 아직 고르지 않았거나, 고른 좌표가 잠겨 있다
	Ready       // 해금된 좌표를 골랐다 — 이동 가능
};

// 좌표 조회 결과 — UI 피드백 분기용 (해당 좌표 없음 / 스토리 잠김 / 이동 가능)
UENUM(BlueprintType)
enum class ESpacetimeSearchResult : uint8
{
	NoMatch,
	Locked,
	Found
};

// 현실의 시공간 좌표 한 칸. DT_SpacetimeData의 행이며 이동 탭 목록의 한 줄이다.
USTRUCT(BlueprintType)
struct FSpacetimeData : public FTableRowBase
{
	GENERATED_BODY()

	// 연도
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	int32 TargetYear = 2010;

	// 월 (1~12). 0이면 미지정 — 날짜 스탬프에 연도만 찍힌다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime", meta = (ClampMin = "0", ClampMax = "12"))
	int32 Month = 0;

	// 일 (1~31). 0이면 미지정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime", meta = (ClampMin = "0", ClampMax = "31"))
	int32 Day = 0;

	// 구역 고유 코드. 연도와 묶어 좌표의 식별자가 된다 (세이브에도 이 쌍이 저장된다)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	int32 AreaCode = 0;

	// 장소 이름 (UI 표시용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	FText PlaceName;

	// 목적지 레벨 이름
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	FName LevelName;

	// 이동 탭 미리보기 (그 좌표의 풍경)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	TSoftObjectPtr<UTexture2D> PreviewTexture;

	// (구) 자유 서식 날짜 — Month/Day로 대체됐다. 표시에는 GetDateText()를 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime|Legacy")
	FText StoryDate;

	// 이 좌표가 열리는 최소 스토리 진행도 (0 = 처음부터 열림)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	int32 RequiredStoryProgress = 0;

	// 이동 탭 목록에 보이는가. 다시는 못 가는 오프닝 들판처럼 목록에서 숨길 좌표는 false
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	bool bListed = true;

	// 이 좌표에서 찍은 사진에 기록될 촬영 대상 식별자.
	// 사진 퀘스트 목표(EQuestObjectiveType::Photo)의 TargetID와 대조된다.
	// 비어 있으면 그 좌표의 사진은 어떤 퀘스트 목표도 진행시키지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacetime")
	FName PhotoSubjectID;

	// 같은 좌표인가 (연도 + 구역 코드)
	bool IsSameCoordinate(const FSpacetimeData& Other) const
	{
		return TargetYear == Other.TargetYear && AreaCode == Other.AreaCode;
	}

	// 연도 서식. 천 단위 쉼표를 넣지 않는다 — 숫자 폰트(DSEG)에 쉼표 글리프가 없어 네모로 깨진다.
	static FText FormatYear(int32 Year)
	{
		FNumberFormattingOptions Options;
		Options.SetUseGrouping(false);
		return FText::AsNumber(Year, &Options);
	}

	FText GetYearText() const { return FormatYear(TargetYear); }

	// 디지캠 날짜 스탬프 서식: 2010.05.12 (월/일 미지정이면 2010)
	FText GetDateText() const
	{
		if (Month <= 0 || Day <= 0)
		{
			return GetYearText();
		}
		return FText::FromString(FString::Printf(TEXT("%04d.%02d.%02d"), TargetYear, Month, Day));
	}
};

// 촬영된 사진 한 장의 데이터
USTRUCT(BlueprintType)
struct FPhotoData
{
	GENERATED_BODY()

	// 촬영된 이미지 스냅샷 (GameInstance outer — 레벨 전환 후에도 유지)
	// 런타임 전용 텍스처라 세이브에 직렬화되지 않음 — 로드 시 CompressedImage에서 재생성
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	TObjectPtr<UTexture2D> Snapshot = nullptr;

	// 세이브 보존용 PNG 압축 데이터 (촬영 시점에 1회 생성)
	UPROPERTY()
	TArray<uint8> CompressedImage;

	// 촬영한 좌표의 연도
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	int32 InGameYear = 0;

	// 장소명
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FText PlaceName;

	// 구역 코드
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	int32 AreaCode = 0;

	// 날짜 스탬프 (FSpacetimeData::GetDateText로 생성, 예: 2010.05.12)
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FText StoryDate;

	// 현실 촬영 시각
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FDateTime RealWorldTime;

	// 무엇을 찍었는가 (퀘스트 목표 판정용).
	// 지금은 촬영 좌표의 FSpacetimeData::PhotoSubjectID가 그대로 들어간다 — 장소 단위 판정.
	// 추후 카메라에 피사체 조준(트레이스)이 생기면 이 필드를 실제 피사체로 채우면 되고,
	// 퀘스트 데이터와 판정 로직은 그대로 둘 수 있다.
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FName SubjectID;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPhotoTaken, const FPhotoData&, Photo);
