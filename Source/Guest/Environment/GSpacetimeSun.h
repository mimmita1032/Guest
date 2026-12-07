// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSpacetimeSun.generated.h"

class UDirectionalLightComponent;

UCLASS()
class GUEST_API AGSpacetimeSun : public AActor
{
	GENERATED_BODY()
	
public:	
	AGSpacetimeSun();

protected:
	virtual void BeginPlay() override;

	// 서브시스템의 시간이 변할 때 호출될 콜백 함수
	UFUNCTION()
	void OnTimeUpdated(float CurrentHour);

#pragma region Curves
protected:
	// 시간(0~24)에 따른 태양의 밝기(Intensity) 그래프
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Curves")
	TObjectPtr<class UCurveFloat> SunIntensityCurve;

	// 이건 달!
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Curves")
	TObjectPtr<class UCurveFloat> MoonIntensityCurve;
#pragma endregion // Curves

#pragma region LevelLook
protected:
	// 해가 뜨고 지는 방위(Yaw). 레벨마다 역광·순광 구도를 고를 수 있게 한다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Look")
	float SunYaw = 0.0f;

	// 켜면 게임 시간과 무관하게 FixedHour의 하늘을 유지한다 (오프닝처럼 시간이 멈춘 장면용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Look")
	bool bUseFixedHour = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Look",
		meta = (EditCondition = "bUseFixedHour", ClampMin = "0.0", ClampMax = "24.0"))
	float FixedHour = 12.0f;

	// 커브가 정한 밝기에 곱하는 레벨별 배율
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacetime|Look", meta = (ClampMin = "0.0"))
	float SunIntensityScale = 1.0f;

#if WITH_EDITOR
	// 에디터에서 값을 바꾸면 뷰포트의 해도 같은 규칙으로 따라오게 한다
	virtual void OnConstruction(const FTransform& Transform) override;
#endif
#pragma endregion // LevelLook

#pragma region Visuals
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UDirectionalLightComponent> MoonLight;
#pragma endregion // Visuals
};
