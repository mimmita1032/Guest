// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GuestGameHUDWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Guest/Characters/Player/GuestCharacter.h"
#include "Guest/Components/CharacterComponents/GuestPawnUIComponent.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/Items/Fragments/GItemFragmentInventory.h"
#include "Guest/Items/Instance/GItemInstance.h"
#include "Guest/Subsystem/GSpacetimeSubsystem.h"
#include "Kismet/GameplayStatics.h"

void UGuestGameHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (AGuestCharacter* GuestChar = Cast<AGuestCharacter>(GetOwningPlayerPawn()))
    {
       if (UGuestPawnUIComponent* PawnUIComp = GuestChar->GetPawnUIComponent())
       {
          // 1. 델리게이트에 C++ 업데이트 함수 바인딩
          PawnUIComp->OnHealthChanged.AddDynamic(this, &UGuestGameHUDWidget::UpdateHealthUI);
          PawnUIComp->OnBatteryChanged.AddDynamic(this, &UGuestGameHUDWidget::UpdateBatteryUI);

          // 2. 바인딩 직후, 현재 체력과 배터리 값을 즉시 UI에 반영하도록 요청
          PawnUIComp->RequestCurrentValues();
       }

       // 3. 인벤토리 퀵슬롯 델리게이트 바인딩
       if (UGInventoryComponent* InvComp = GuestChar->FindComponentByClass<UGInventoryComponent>())
       {
          InvComp->OnInventoryChanged.AddDynamic(this, &UGuestGameHUDWidget::UpdateQuickSlotsUI);
          
          // HUD가 켜질 때 퀵슬롯 아이콘도 최초 1회 즉시 갱신
          UpdateQuickSlotsUI();
       }
    }

    // 4. 액정 날짜 스탬프 — 게임 시계가 흐를 때마다 갱신 (분 단위로만 다시 그린다)
    if (UGameInstance* GI = GetGameInstance())
    {
       if (UGSpacetimeSubsystem* Spacetime = GI->GetSubsystem<UGSpacetimeSubsystem>())
       {
          Spacetime->OnTimeChanged.AddDynamic(this, &UGuestGameHUDWidget::HandleTimeChanged);
       }
    }
    LastStampMinute = -1;
    LastTimerSecond = -1;
    UpdateStamp();
}

void UGuestGameHUDWidget::NativeDestruct()
{
    if (UGameInstance* GI = GetGameInstance())
    {
       if (UGSpacetimeSubsystem* Spacetime = GI->GetSubsystem<UGSpacetimeSubsystem>())
       {
          Spacetime->OnTimeChanged.RemoveDynamic(this, &UGuestGameHUDWidget::HandleTimeChanged);
       }
    }
    Super::NativeDestruct();
}

void UGuestGameHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // REC 타이머: 이번 세션의 플레이 시간. 초가 바뀔 때만 다시 쓴다
    if (Txt_Timer)
    {
       const int32 Total = FMath::FloorToInt(UGameplayStatics::GetTimeSeconds(this));
       if (Total != LastTimerSecond)
       {
          LastTimerSecond = Total;
          Txt_Timer->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d:%02d"), Total / 3600, (Total / 60) % 60, Total % 60)));
       }
    }
}

void UGuestGameHUDWidget::HandleTimeChanged(float CurrentHour)
{
    UpdateStamp();
}

void UGuestGameHUDWidget::UpdateStamp()
{
    if (!Txt_Stamp) return;

    UGameInstance* GI = GetGameInstance();
    UGSpacetimeSubsystem* Spacetime = GI ? GI->GetSubsystem<UGSpacetimeSubsystem>() : nullptr;
    if (!Spacetime) return;

    // PIE 시작 레벨처럼 PostLoadMap 훅을 놓친 경우 여기서 좌표를 확정한다 (이미 확정이면 즉시 반환)
    Spacetime->EnsureCurrentLocation();

    const float Hour = Spacetime->GetCurrentHour();
    const int32 Minutes = FMath::Clamp(FMath::FloorToInt(Hour * 60.f), 0, 24 * 60 - 1);
    if (Minutes == LastStampMinute) return;
    LastStampMinute = Minutes;

    // 날짜는 지금 서 있는 좌표의 것. 좌표가 미확정인 레벨(개발용 맵 등)이면 시계만 찍는다
    FString Date;
    if (Spacetime->HasCurrentLocation())
    {
       Date = Spacetime->GetCurrentLocation().GetDateText().ToString() + TEXT(" ");
    }
    Txt_Stamp->SetText(FText::FromString(FString::Printf(TEXT("%s%02d:%02d"), *Date, Minutes / 60, Minutes % 60)));
}

void UGuestGameHUDWidget::UpdateHealthUI(float CurrentHealth, float MaxHealth)
{
    if (MaxHealth > 0.f && PB_Health)
    {
       PB_Health->SetPercent(CurrentHealth / MaxHealth);
    }
    
    if (Text_Health)
    {
       Text_Health->SetText(FText::AsNumber(FMath::RoundToInt(CurrentHealth)));
    }
}

void UGuestGameHUDWidget::UpdateBatteryUI(float CurrentBattery, float MaxBattery)
{
    if (MaxBattery > 0.f && PB_Battery)
    {
       PB_Battery->SetPercent(CurrentBattery / MaxBattery);
    }
    
    if (Text_Battery)
    {
       Text_Battery->SetText(FText::AsNumber(FMath::RoundToInt(CurrentBattery)));
    }
}

void UGuestGameHUDWidget::UpdateQuickSlotsUI()
{
    AGuestCharacter* GuestChar = Cast<AGuestCharacter>(GetOwningPlayerPawn());
    if (!GuestChar) return;

    UGInventoryComponent* InvComp = GuestChar->FindComponentByClass<UGInventoryComponent>();
    if (!InvComp) return;

    // UI 이미지 배열화 (4칸으로 복구)
    TArray<UImage*> QuickSlotImages = { Img_QuickSlot_0, Img_QuickSlot_1, Img_QuickSlot_2, Img_QuickSlot_3 };

    for (int32 i = 0; i < QuickSlotImages.Num(); ++i)
    {
        UImage* TargetImage = QuickSlotImages[i];
        if (!TargetImage) continue;

        // 칸 전체(테두리 포함) — 빈 칸은 테두리째 숨긴다. 빈 회색 상자가 떠 있으면 미완성처럼 보인다
        UWidget* SlotRoot = TargetImage;
        while (SlotRoot->GetParent() && SlotRoot->GetParent()->GetFName() != FName(TEXT("Box_QuickSlots")))
        {
            SlotRoot = SlotRoot->GetParent();
        }

        FInventoryItemHandle QuickHandle = InvComp->GetQuickSlotItem(i);
        TSoftObjectPtr<UTexture2D> IconToSet = nullptr;

        if (QuickHandle.IsValid())
        {
            if (UGItemInstance* ItemInst = InvComp->GetItemByHandle(QuickHandle))
            {
                if (const UGItemFragmentInventory* InvFrag = ItemInst->FindFragmentByClass<UGItemFragmentInventory>())
                {
                    IconToSet = InvFrag->ItemIcon;
                }
            }
        }

        // 아이콘 적용 및 가시성 설정
        if (IconToSet.IsValid() || IconToSet.IsPending())
        {
            TargetImage->SetBrushFromSoftTexture(IconToSet);
            TargetImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            SlotRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            TargetImage->SetVisibility(ESlateVisibility::Hidden);
            SlotRoot->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}