// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GDigicamTabBase.generated.h"

class UGuestCommonButton;
class UGDigicamComponent;

/**
 * UGDigicamTabBase
 *
 * 디지캠 메뉴의 모든 탭 페이지가 상속하는 베이스.
 * 탭이 활성/비활성될 때 데이터 갱신 훅을 주고, 공통 버튼 두 개(선택)를 디지캠 컴포넌트에 연결한다.
 *  - Btn_Shutter : 메뉴를 닫고 카메라를 든다 (UGDigicamComponent::RaiseCamera)
 *  - Btn_Travel  : 좌표가 맞은 시공간으로 이동 (UGDigicamComponent::HandleTravel)
 * WBP에 같은 이름의 WBP_GuestCommonButton을 두면 자동으로 묶인다. 없으면 무시한다.
 */
UCLASS(Abstract, BlueprintType)
class GUEST_API UGDigicamTabBase : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 탭 활성화 시 데이터 갱신용 (C++ 서브클래스는 _Implementation override). */
	UFUNCTION(BlueprintNativeEvent, Category = "Digicam|Tab")
	void OnTabActivated();
	virtual void OnTabActivated_Implementation() {}

	UFUNCTION(BlueprintNativeEvent, Category = "Digicam|Tab")
	void OnTabDeactivated();
	virtual void OnTabDeactivated_Implementation() {}

protected:
	virtual void NativeOnInitialized() override;

	/** 소유 폰의 디지캠 컴포넌트. 없으면 nullptr. */
	UFUNCTION(BlueprintPure, Category = "Digicam|Tab")
	UGDigicamComponent* GetDigicam() const;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Tab", meta = (BindWidgetOptional))
	TObjectPtr<UGuestCommonButton> Btn_Shutter;

	UPROPERTY(BlueprintReadOnly, Category = "Digicam|Tab", meta = (BindWidgetOptional))
	TObjectPtr<UGuestCommonButton> Btn_Travel;

private:
	void HandleShutterClicked();
	void HandleTravelClicked();
};
