// Copyright (c) 2026 Anything Left Behind?. All rights reserved.


#include "Guest/Core/Controllers/GuestPlayerController.h"
#include "Guest/Core/Cheats/GuestCheatManager.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "Blueprint/UserWidget.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/UI/Layout/GuestPrimaryLayout.h"
#include "Guest/Utils/GLog.h"
#include "Kismet/GameplayStatics.h"
#include "Guest/Save/GuestSaveGame.h"
#include "Guest/UI/SaveLoad/GuestSaveBoardWidget.h"
#include "Guest/UI/SaveLoad/GuestLoadBoardWidget.h"
#include "Guest/Core/GameInstance/GuestGameInstance.h"
#include "Guest/Save/GuestMapPackageUtils.h"
#include "Guest/Save/GuestSaveSlotNames.h"
#include "Guest/GameplayTags/GuestGameplayTags.h"
#include "Guest/GAS/GuestAttributeSet.h"
#include "Guest/UI/Subsystems/GuestUISubsystem.h"
#include "Guest/UI/Subsystems/GPhotoLibrarySubsystem.h"
#include "Guest/Subsystem/GQuestSubsystem.h"
#include "Guest/Subsystem/GSpacetimeSubsystem.h"
#include "Guest/Subsystem/GSkillMasterySubsystem.h"
#include "Guest/Data/DataAssets/GSkillDefinition.h"
#include "Guest/UI/Widget/Quest/GQuestTrackerWidget.h"
#include "Guest/UI/Settings/GuestUISettings.h"
#include "Guest/AI/GuestTeamIds.h"
#include "Guest/Characters/Player/GuestCharacter.h"



namespace
{
	const FString GGuestTestSaveSlot(TEXT("GuestTestSlot"));
}

AGuestPlayerController::AGuestPlayerController()
{
	// 디버그 콘솔 명령은 치트 매니저가 맡는다 (출시 빌드에는 만들어지지 않는다)
	CheatClass = UGuestCheatManager::StaticClass();
}

void AGuestPlayerController::UpdateRotation(float DeltaTime)
{
	Super::UpdateRotation(DeltaTime);

	if (const AGuestCharacter* GuestChar = Cast<AGuestCharacter>(GetPawn()))
	{
		FRotator NewRotation = GetControlRotation();
		NewRotation.Pitch = FMath::ClampAngle(
			FRotator::NormalizeAxis(NewRotation.Pitch),
			GuestChar->GetMinViewPitch(),
			GuestChar->GetMaxViewPitch());
		SetControlRotation(NewRotation);
	}
}

FGenericTeamId AGuestPlayerController::GetGenericTeamId() const
{
	return FGenericTeamId(GuestTeamIds::Player);
}

void AGuestPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 로컬 플레이어인 경우에만 UI 레이아웃 생성
	if (IsLocalController())
	{
		CreatePrimaryLayout();

		if (QuestTrackerClass)
		{
			QuestTrackerInstance = CreateWidget<UGQuestTrackerWidget>(this, QuestTrackerClass);
			if (QuestTrackerInstance)
			{
				QuestTrackerInstance->AddToViewport(10);
			}
		}
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
	if (UGuestUISubsystem* UISys = UGuestUISubsystem::Get(this))
	{
		UISys->PushWidget(GuestGameplayTags::TAG_WidgetStack_GameHUD, GuestGameplayTags::TAG_Widget_GameHUD);
		UE_LOG(LogGSystem, Log, TEXT("UI 시스템: 메인 화면 로드 요청 완료"));
	}
	
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

// 디버그 및 테스트용 UI (Common UI 미사용)
void AGuestPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (IA_ToggleDebugUI)
		{
			EIC->BindAction(IA_ToggleDebugUI, ETriggerEvent::Started, this, &AGuestPlayerController::ToggleDebugUI);
		}
		if (IA_SaveGame)
		{
			EIC->BindAction(IA_SaveGame, ETriggerEvent::Started, this, &AGuestPlayerController::ShowSaveBoard);
		}
		if (IA_LoadGame)
		{
			EIC->BindAction(IA_LoadGame, ETriggerEvent::Started, this, &AGuestPlayerController::ShowLoadBoard);
		}
		// IA_ToggleInventory는 AGuestCharacter::SetupPlayerInputComponent에서 바인딩
	}
}

#pragma region PrimaryLayout

void AGuestPlayerController::CreatePrimaryLayout()
{
	// 1. UI 설정 로드
	const UGuestUISettings* UISettings = GetDefault<UGuestUISettings>();
	if (!UISettings) return;

	// 2. Primary Layout 클래스 소프트 레퍼런스 확인
	TSoftClassPtr<UUserWidget> LayoutClassPtr = UISettings->PrimaryLayoutClass;
	if (LayoutClassPtr.IsNull())
	{
		UE_LOG(LogGSystem, Error, TEXT("[GuestUI] GuestUISettings에 PrimaryLayoutClass가 설정되지 않았습니다!"));
		return;
	}

	// 3. 클래스 동기 로드 (최상위 레이아웃은 게임 시작 시 즉시 필요하므로 동기 로드)
	UClass* LayoutClass = LayoutClassPtr.LoadSynchronous();
	if (!LayoutClass) return;

	// 4. 위젯 생성 및 뷰포트 추가
	PrimaryLayout = CreateWidget<UGuestPrimaryLayout>(this, LayoutClass);
	if (PrimaryLayout)
	{
		PrimaryLayout->AddToViewport(0); // 가장 낮은 ZOrder로 시작 (내부 스택들이 그 위를 덮음)
		
		// 참고: PrimaryLayout->NativeOnInitialized() 내부에서 
		// 각 Stack들을 Subsystem에 RegisterStack하게 됩니다.
		UE_LOG(LogGSystem, Log, TEXT("[GuestUI] Primary Layout 생성 및 뷰포트 추가 완료."));
	}
}


UGuestUISubsystem* AGuestPlayerController::GetUISubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UGuestUISubsystem>();
	}
	return nullptr;
}
#pragma endregion

#pragma region DebugUI


void AGuestPlayerController::ToggleDebugUI()
{
	if (!DebugWidgetClass)
	{
		G_ERR(TEXT("DebugWidgetClass가 할당되지 않았습니다! BP_GuestPlayerController의 디테일 패널을 확인하세요."));
		return;
	}
	// 위젯이 아직 생성되지 않았다면 최초 1회 생성하여 메모리에 할당
	if (!DebugWidgetInstance && DebugWidgetClass)
	{
		DebugWidgetInstance = CreateWidget<UUserWidget>(this, DebugWidgetClass);
	}

	if (DebugWidgetInstance)
	{
		if (DebugWidgetInstance->IsInViewport())
		{
			// [끄기] 화면에서 제거하고 조작을 게임 전용으로 변경
			DebugWidgetInstance->RemoveFromParent();
			
			FInputModeGameOnly InputMode;
			SetInputMode(InputMode);
			bShowMouseCursor = false;
			
			G_LOG(TEXT("디버그 UI 비활성화"));
		}
		else
		{
			// [켜기] 화면에 추가하고 조작을 UI 포함 모드로 변경
			DebugWidgetInstance->AddToViewport();
			
			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(DebugWidgetInstance->TakeWidget());
			SetInputMode(InputMode);
			bShowMouseCursor = true;
			
			G_LOG(TEXT("디버그 UI 활성화"));
		}
	}
}
#pragma endregion

#pragma region SaveGame

bool AGuestPlayerController::SaveCurrentGameToSlot(const FString& SlotName, int32 UserIndex)
{
	// 저장 내용은 게임 인스턴스가 정한다 — 여기는 블루프린트·UI가 부르는 입구만 남긴다
	UGuestGameInstance* GI = Cast<UGuestGameInstance>(GetGameInstance());
	return GI && GI->SaveToSlot(SlotName, UserIndex);
}

void AGuestPlayerController::OnSaveGamePressed(const FInputActionValue& Value)
{
	SaveCurrentGameToSlot(GGuestTestSaveSlot, GuestSaveSlots::DefaultUserIndex());
}

void AGuestPlayerController::OnLoadGamePressed(const FInputActionValue& Value)
{
	if (UGuestGameInstance* GI = Cast<UGuestGameInstance>(GetGameInstance()))
	{
		GI->RequestLoadFromSlot(GGuestTestSaveSlot, GuestSaveSlots::DefaultUserIndex());
	}
}

void AGuestPlayerController::ShowSaveBoard()
{
	if (UGuestUISubsystem* UISubsystem = GetUISubsystem())
	{
		UISubsystem->ToggleWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_SaveBoard, GuestGameplayTags::TAG_Widget_LoadBoard);
	}
}

void AGuestPlayerController::ShowLoadBoard()
{
	if (UGuestUISubsystem* UISubsystem = GetUISubsystem())
	{
		UISubsystem->ToggleWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_LoadBoard, GuestGameplayTags::TAG_Widget_SaveBoard);
	}
}

#pragma endregion



#pragma region Inventory
/* void AGuestPlayerController::OnToggleInventory()
{
	if (UGuestUISubsystem* UISubsystem = GetUISubsystem())
	{
		UISubsystem->PushWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_Inventory);
		G_LOG(TEXT("인벤토리 토글: GameMenu 스택에 위젯 푸시 요청함"));
	}
} */
#pragma endregion
