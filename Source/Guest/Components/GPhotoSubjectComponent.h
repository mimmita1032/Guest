// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GPhotoSubjectComponent.generated.h"

/**
 * 사진에 찍힐 수 있는 피사체 하나를 표시한다.
 *
 * 블록아웃 건물은 StaticMeshActor 수십 개로 흩어져 있어서 오너 액터의 바운즈만으로는
 * "그 건물"을 감쌀 수 없다. 그래서 기본은 이 컴포넌트 자신의 트랜스폼 + BoxExtent이며,
 * 액터 하나가 곧 피사체인 경우에만 bUseOwnerBounds를 켠다.
 * 박스로 감싸기 어려운 대상(흩어진 집들)은 bUseTaggedActors로 액터에 태그를 달아 지정한다.
 *
 * BeginPlay에 UGPhotoSubjectRegistrySubsystem으로 자기등록한다 — 셔터를 누를 때마다
 * 월드 전체 액터를 훑지 않기 위해서다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class GUEST_API UGPhotoSubjectComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UGPhotoSubjectComponent();

	// 이 피사체를 찍었을 때 FPhotoData::SubjectID에 기록될 값.
	// 사진 퀘스트 목표(EQuestObjectiveType::Photo)의 TargetID와 대조된다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject")
	FName SubjectID;

	// 뷰파인더에 "지금 이것이 잡혔다"고 띄울 이름. 비어 있으면 이름 없이 인식 표시만 한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject")
	FText DisplayName;

	// 화면을 이만큼도 채우지 못하면 "찍었다"고 보지 않는다 (1.0 = 화면 전체).
	// 화면에 실제로 보이는 넓이다 — 가려진 부분, 박스 안의 빈 하늘은 세지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinScreenCoverage = 0.03f;

	// 화면을 이만큼 채우면 크기 점수가 만점이다. 탑처럼 가늘어서 화면을 넓게 채울 수 없는
	// 피사체는 이 값을 낮춰야 "잘 찍힘"이 나온다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject",
		meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float GoodScreenCoverage = 0.25f;

	// 같은 프레임에 여러 피사체가 잡혔을 때의 우선순위 가중치.
	// 랜드마크처럼 "이건 찍으면 이거다" 싶은 대상을 살짝 밀어줄 때 쓴다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject",
		meta = (ClampMin = "0.01"))
	float ScoreWeight = 1.0f;

	// 켜면 박스 대신 액터 태그로 피사체를 가린다: SubjectID와 같은 이름의 태그가 붙은 액터가
	// 화면에 보이면 그것이 피사체다. 집 수십 채가 흩어진 마을처럼 박스 하나로 감싸면
	// 사이사이의 바닥과 빈터까지 딸려 들어오는 대상에 쓴다. 이 컴포넌트는 이름과 기준값만 준다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject")
	bool bUseTaggedActors = false;

	// 켜면 오너 액터의 바운즈를 쓴다. 액터 하나가 통째로 피사체인 경우에만 의미가 있다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject")
	bool bUseOwnerBounds = false;

	// bUseOwnerBounds가 꺼져 있을 때 쓰는 박스 반크기 (컴포넌트 로컬 기준).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo Subject",
		meta = (EditCondition = "!bUseOwnerBounds"))
	FVector BoxExtent = FVector(500.0f, 500.0f, 500.0f);

	// 판정에 쓸 월드 공간 박스를 돌려준다. 회전은 무시하고 축정렬 박스로 근사한다 —
	// 블록아웃 단계에서 회전까지 따질 만큼의 정밀도가 필요하지 않다.
	void GetWorldBox(FVector& OutCenter, FVector& OutExtent) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
