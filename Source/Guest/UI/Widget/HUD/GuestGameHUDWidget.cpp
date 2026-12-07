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

       // 3-1. 뷰파인더 표시 — 카메라 컴포넌트가 알려주는 대로 그리기만 한다
       if (UGCameraComponent* CamComp = GuestChar->FindComponentByClass<UGCameraComponent>())
       {
          CamComp->OnAimChanged.AddUniqueDynamic(this, &UGuestGameHUDWidget::HandlePhotoAimChanged);
          CamComp->OnAimZoomChanged.AddUniqueDynamic(this, &UGuestGameHUDWidget::HandlePhotoZoomChanged);
          CamComp->OnFramedSubjectChanged.AddUniqueDynamic(this, &UGuestGameHUDWidget::HandleFramedSubjectChanged);
          CamComp->OnShutterResult.AddUniqueDynamic(this, &UGuestGameHUDWidget::HandleShutterResult);

          HandlePhotoAimChanged(CamComp->IsAiming());
          HandlePhotoZoomChanged(CamComp->GetAimZoomFactor());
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

    // 디자이너에 넣어 둔 미리보기 문구가 첫 프레임에 비치지 않게 비워 둔다
    FlashAlpha = 0.0f;
    ShotResultTimer = 0.0f;
    if (Img_Flash) Img_Flash->SetVisibility(ESlateVisibility::Collapsed);
    if (Txt_ShotResult) Txt_ShotResult->SetVisibility(ESlateVisibility::Collapsed);
    HandleFramedSubjectChanged(NAME_None, FText::GetEmpty(), EPhotoGrade::None);
}

void UGuestGameHUDWidget::RefreshFocusFrame()
{
    if (!Img_AFFrame) return;

    FLinearColor Color = FocusFrameIdleColor;
    if (bViewfinderAiming)
    {
       // 주황은 "지금 찍으면 의뢰에 쓸 수 있다"는 뜻으로만 쓴다
       if (FramedGrade >= EPhotoGrade::Good)
       {
          Color = SubjectFoundColor;
       }
       else if (FramedGrade == EPhotoGrade::Rough)
       {
          Color = SubjectRoughColor;
       }
       else
       {
          Color = FLinearColor(SubjectNoneColor.R, SubjectNoneColor.G, SubjectNoneColor.B, 0.9f);
       }
    }
    Img_AFFrame->SetBrushTintColor(FSlateColor(Color));
}

void UGuestGameHUDWidget::HandlePhotoAimChanged(bool bAiming)
{
    bViewfinderAiming = bAiming;
    RefreshFocusFrame();

    if (Panel_Viewfinder)
    {
       Panel_Viewfinder->SetVisibility(bAiming ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}

void UGuestGameHUDWidget::HandlePhotoZoomChanged(float ZoomFactor)
{
    if (Txt_Zoom)
    {
       Txt_Zoom->SetText(FText::FromString(FString::Printf(TEXT("x%.1f"), ZoomFactor)));
    }
}

void UGuestGameHUDWidget::HandleFramedSubjectChanged(FName SubjectID, const FText& DisplayName, EPhotoGrade Grade)
{
    FramedGrade = SubjectID.IsNone() ? EPhotoGrade::None : Grade;
    RefreshFocusFrame();

    if (!Txt_Subject) return;

    if (SubjectID.IsNone())
    {
       // 화면에 걸쳐 있긴 한 것이 있으면 무엇을 어떻게 하면 잡히는지 알려준다
       Txt_Subject->SetText(DisplayName.IsEmpty()
          ? NSLOCTEXT("GuestViewfinder", "SubjectNone", "피사체 없음")
          : FText::Format(NSLOCTEXT("GuestViewfinder", "SubjectNearMiss", "{0}  ·  초점 틀에 맞춰 보세요"), DisplayName));
       Txt_Subject->SetColorAndOpacity(FSlateColor(SubjectNoneColor));
       return;
    }

    // 이름을 안 붙인 피사체도 "무언가 잡혔다"는 것은 알려준다
    const FText Name = DisplayName.IsEmpty() ? NSLOCTEXT("GuestViewfinder", "SubjectFound", "피사체") : DisplayName;

    FText Line;
    switch (Grade)
    {
    case EPhotoGrade::Great:
       Line = FText::Format(NSLOCTEXT("GuestViewfinder", "FramedGreat", "{0}  ·  잘 잡힘"), Name);
       break;
    case EPhotoGrade::Good:
       Line = FText::Format(NSLOCTEXT("GuestViewfinder", "FramedGood", "{0}  ·  괜찮음"), Name);
       break;
    default:
       // 무엇이 모자란지까지 말해 준다 — 그래야 다가가거나 가운데로 옮긴다
       Line = FText::Format(NSLOCTEXT("GuestViewfinder", "FramedRough", "{0}  ·  흐릿함 — 더 크게, 가운데로"), Name);
       break;
    }

    Txt_Subject->SetText(Line);
    Txt_Subject->SetColorAndOpacity(FSlateColor(Grade >= EPhotoGrade::Good ? SubjectFoundColor : SubjectRoughColor));
}

void UGuestGameHUDWidget::HandleShutterResult(EPhotoShutterResult Result, FName SubjectID, const FText& SubjectName, EPhotoGrade Grade)
{
    // 플래시는 실제로 찍혔을 때만 — 남지 않았는데 번쩍이면 찍힌 줄 안다
    if (Result == EPhotoShutterResult::Success && Img_Flash)
    {
       FlashAlpha = 1.0f;
       Img_Flash->SetRenderOpacity(1.0f);
       Img_Flash->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    if (!Txt_ShotResult) return;

    const FText Name = SubjectName.IsEmpty() ? NSLOCTEXT("GuestViewfinder", "SubjectFound", "피사체") : SubjectName;

    FText Message;
    switch (Result)
    {
    case EPhotoShutterResult::Success:
       if (SubjectID.IsNone())
       {
          Message = NSLOCTEXT("GuestViewfinder", "ShotSavedPlain", "사진을 찍었다");
       }
       else if (Grade == EPhotoGrade::Great)
       {
          Message = FText::Format(NSLOCTEXT("GuestViewfinder", "ShotGreat", "{0} — 잘 찍혔다"), Name);
       }
       else if (Grade == EPhotoGrade::Good)
       {
          Message = FText::Format(NSLOCTEXT("GuestViewfinder", "ShotGood", "{0} — 찍었다"), Name);
       }
       else
       {
          Message = FText::Format(NSLOCTEXT("GuestViewfinder", "ShotRough", "{0} — 흐릿하게 찍혔다"), Name);
       }
       break;
    case EPhotoShutterResult::NoSubject:
       Message = NSLOCTEXT("GuestViewfinder", "ShotNoSubject", "아무것도 담기지 않았다");
       break;
    case EPhotoShutterResult::NoSpace:
       Message = NSLOCTEXT("GuestViewfinder", "ShotNoSpace", "가방에 사진을 넣을 자리가 없다");
       break;
    default:
       Message = NSLOCTEXT("GuestViewfinder", "ShotFailed", "찍지 못했다");
       break;
    }

    Txt_ShotResult->SetText(Message);
    Txt_ShotResult->SetVisibility(ESlateVisibility::HitTestInvisible);
    ShotResultTimer = ShotResultDuration;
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

    if (FlashAlpha > 0.0f && Img_Flash)
    {
       FlashAlpha = FMath::Max(0.0f, FlashAlpha - InDeltaTime / FlashDuration);
       Img_Flash->SetRenderOpacity(FlashAlpha);
       if (FlashAlpha <= 0.0f)
       {
          Img_Flash->SetVisibility(ESlateVisibility::Collapsed);
       }
    }

    if (ShotResultTimer > 0.0f && Txt_ShotResult)
    {
       ShotResultTimer -= InDeltaTime;
       if (ShotResultTimer <= 0.0f)
       {
          Txt_ShotResult->SetVisibility(ESlateVisibility::Collapsed);
       }
    }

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