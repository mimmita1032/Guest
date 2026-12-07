// Copyright (c) 2026 Anything Left Behind?. All rights reserved.


#include "GSpacetimeSun.h"
#include "Components/DirectionalLightComponent.h"
#include "Guest/Subsystem/GSpacetimeSubsystem.h"
#include "Kismet/GameplayStatics.h"

AGSpacetimeSun::AGSpacetimeSun()
{
	PrimaryActorTick.bCanEverTick = false;

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	RootComponent = SunLight;
	SunLight->SetMobility(EComponentMobility::Movable);
	//SkyAtmoSphere에 태양 본체 그리게
	SunLight->bAtmosphereSunLight = true;

#pragma region MoonSetup
	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
	MoonLight->SetupAttachment(RootComponent);
	MoonLight->SetMobility(EComponentMobility::Movable);
	
	//태양(Index 0)과 겹치지 않게 Index를 1로 설정
	MoonLight->bAtmosphereSunLight = true;
	MoonLight->AtmosphereSunLightIndex = 1;
#pragma endregion // MoonSetup
}

void AGSpacetimeSun::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGSpacetimeSubsystem* SpacetimeSS = GI->GetSubsystem<UGSpacetimeSubsystem>())
		{
			SpacetimeSS->OnTimeChanged.AddDynamic(this, &AGSpacetimeSun::OnTimeUpdated);
			
			OnTimeUpdated(SpacetimeSS->GetCurrentHour());
		}
	}
}

#if WITH_EDITOR
void AGSpacetimeSun::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 게임 시간이 없는 에디터에서는 고정 시각일 때만 미리 보여 준다
	if (bUseFixedHour)
	{
		OnTimeUpdated(FixedHour);
	}
}
#endif

void AGSpacetimeSun::OnTimeUpdated(float CurrentHour)
{
	if (bUseFixedHour)
	{
		CurrentHour = FixedHour;
	}

	// 언리얼의 Pitch(Y축 회전) 기준:
	// -90 = 직각으로 내려쬠 (정오, 12시)
	// 0 = 지평선 (일출 6시)
	// -180 = 지평선 반대편 (일몰 18시)
	// 90 = 직각으로 올려쬠 (자정, 0시/24시 - 바닥 아래)

#pragma region SunRotation
	// 24시간을 360도로 변환하는 선형 보간
	float CalculatedPitch = (CurrentHour / 24.0f) * -360.0f + 90.0f;
	// 방위는 레벨이 정한 SunYaw를 쓴다
	FRotator NewRotation = FRotator(CalculatedPitch, SunYaw, 0.0f);
	// 라이트 컴포넌트에 새로운 회전값 적용
	SunLight->SetWorldRotation(NewRotation);
#pragma endregion

#pragma region CurveApplication
	if (SunIntensityCurve)
	{
		// 커브에서 현재 시간(CurrentHour)에 해당하는 밝기 값을 가져오게
		float NewSunIntensity = SunIntensityCurve->GetFloatValue(CurrentHour);
		SunLight->SetIntensity(NewSunIntensity * SunIntensityScale);
	}
#pragma endregion // CurveApplication

#pragma region MoonRotation
	if (MoonLight)
	{
		// 태양의 고도(Pitch)에 180도 더함
		float MoonPitch = CalculatedPitch + 180.0f;
		FRotator MoonRotation = FRotator(MoonPitch, SunYaw, 0.0f);
		MoonLight->SetWorldRotation(MoonRotation);

		if (MoonIntensityCurve)
		{
			// 커브에서 현재 시간에 해당하는 달의 밝기 값을 가져오게
			float NewMoonIntensity = MoonIntensityCurve->GetFloatValue(CurrentHour);
			MoonLight->SetIntensity(NewMoonIntensity);
		}
	}
#pragma endregion // MoonRotation
}

