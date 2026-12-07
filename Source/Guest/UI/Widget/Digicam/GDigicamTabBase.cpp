// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GDigicamTabBase.h"

#include "GameFramework/Pawn.h"
#include "Guest/Components/GDigicamComponent.h"
#include "Guest/UI/Base/GuestCommonButton.h"

void UGDigicamTabBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Btn_Shutter)
	{
		Btn_Shutter->OnClicked().AddUObject(this, &ThisClass::HandleShutterClicked);
	}
	if (Btn_Travel)
	{
		Btn_Travel->OnClicked().AddUObject(this, &ThisClass::HandleTravelClicked);
	}
}

UGDigicamComponent* UGDigicamTabBase::GetDigicam() const
{
	if (const APawn* Pawn = GetOwningPlayerPawn())
	{
		return Pawn->FindComponentByClass<UGDigicamComponent>();
	}
	return nullptr;
}

void UGDigicamTabBase::HandleShutterClicked()
{
	if (UGDigicamComponent* Digicam = GetDigicam())
	{
		// 메뉴 안에서는 찍지 않는다 — 메뉴를 닫고 카메라를 든 뒤, 화면을 보며 찍는다
		Digicam->RaiseCamera();
	}
}

void UGDigicamTabBase::HandleTravelClicked()
{
	if (UGDigicamComponent* Digicam = GetDigicam())
	{
		Digicam->HandleTravel();
	}
}
