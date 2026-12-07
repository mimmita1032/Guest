// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GuestCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "Guest/Components/Interaction/GInteractionComponent.h"
#include "InputMappingContext.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "EnhancedInputSubsystems.h"
#include "Guest/Utils/GLog.h"
#include "Guest/Subsystem/GSpacetimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Guest/Components/GDigicamComponent.h"
#include "Guest/Components/GCameraComponent.h"
// 데이터 에셋 헤더 추가
#include "Guest/Data/DataAssets/GCharacterDataAsset.h"
#include "Guest/GameplayTags/GuestGameplayTags.h"
#include "Guest/UI/Subsystems/GuestUISubsystem.h"
//gas
#include "Guest/GAS/GuestAbilitySystemComponent.h"
#include "Guest/GAS/GuestAttributeSet.h"
//gas DATA
#include "Guest/DATA/DataAssets/GCharacterGASData.h"
//인풋 구성
#include "Guest/Data/Input/GInputConfigData.h"
#include "Guest/Components/Input/GuestInputComponent.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/Components/CharacterComponents/GItemPlacementComponent.h"
#include "Guest/Components/CharacterComponents/GuestPawnUIComponent.h"

// Sets default values
AGuestCharacter::AGuestCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComp"));
    SpringArmComp->SetupAttachment(RootComponent);
    SpringArmComp->SetRelativeLocation(FVector(0.0f, 0.0f, 15.0f));
    SpringArmComp->bUsePawnControlRotation = true;
    SpringArmComp->bInheritPitch = true;
    SpringArmComp->bInheritYaw = true;
    SpringArmComp->bInheritRoll = true;
    
    SpringArmComp->bDoCollisionTest = true;
    SpringArmComp->ProbeSize = 20.0f;
    SpringArmComp->ProbeChannel = ECC_Camera;
    SpringArmComp->TargetOffset = FVector::ZeroVector;
    SpringArmComp->SocketOffset = FVector(0.0f, 75.0f, 0.0f);
    SpringArmComp->bEnableCameraRotationLag = true;
    SpringArmComp->CameraRotationLagSpeed = 15.0f;
    SpringArmComp->bEnableCameraLag = true;
    SpringArmComp->CameraLagSpeed = 12.0f;
    
    CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComp"));
    CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
    CameraComp->bUsePawnControlRotation = false;
    
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

    InventoryComponent   = CreateDefaultSubobject<UGInventoryComponent>(TEXT("InventoryComponent"));
    ItemPlacementComponent = CreateDefaultSubobject<UGItemPlacementComponent>(TEXT("ItemPlacementComponent"));
    InteractionComponent = CreateDefaultSubobject<UGInteractionComponent>(TEXT("InteractionComponent"));
    DigicamComponent = CreateDefaultSubobject<UGDigicamComponent>(TEXT("DigicamComponent"));
    CameraComponent = CreateDefaultSubobject<UGCameraComponent>(TEXT("CameraComponent"));
    
    // 연산용 초기값
    TargetZoomLength = 400.0f;
    ZoomSpeed = 10.0f;
    SmoothedZoomLength = TargetZoomLength;
   
   GuestAbilitySystemComponent = CreateDefaultSubobject<UGuestAbilitySystemComponent>(TEXT("GuestAbilitySystemComponent"));
   GuestAttributeSet = CreateDefaultSubobject<UGuestAttributeSet>(TEXT("GuestAttributeSet"));
   PawnUIComponent = CreateDefaultSubobject<UGuestPawnUIComponent>(TEXT("PawnUIComponent"));
}

void AGuestCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (SpringArmComp)
    {
       SpringArmComp->SetRelativeLocation(FVector::ZeroVector);
       SpringArmComp->SocketOffset = FVector::ZeroVector;
       SpringArmComp->TargetOffset = FVector(0.0f, 0.0f, 60.0f);
    }

    if (CameraComp)
    {
       CameraComp->SetRelativeLocation(FVector::ZeroVector);
    }

    if (CameraComponent)
    {
        CameraComponent->OnAimChanged.AddDynamic(this, &AGuestCharacter::HandlePhotoAimChanged);
        if (CameraComp)
        {
            DefaultCameraPitch = CameraComp->GetRelativeRotation().Pitch;
        }
    }
    
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
       // 피치 제한은 SpringArm이 읽는 ControlRotation에 직접 걸어야 해서 LookAction에서 클램프함
       // (PlayerCameraManager->ViewPitchMin/Max는 이 카메라 구조에 영향 없음)
       if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
       {
          Subsystem->ClearAllMappings();
          Subsystem->AddMappingContext(DefaultMappingContext, 0);
       }
    }

    // 데이터 에셋에서 수치 로드
   if (CharacterData)
   {
      GetCharacterMovement()->MaxWalkSpeed = CharacterData->WalkSpeed;
      GetCharacterMovement()->MaxWalkSpeedCrouched = CharacterData->CrouchSpeed;
      // 점프력 세팅 추가
      GetCharacterMovement()->JumpZVelocity = CharacterData->JumpZVelocity;

      // 줌 연산용 초기값 세팅 (초기 타겟 거리를 범위 안으로 클램핑)
      TargetZoomLength = FMath::Clamp(CharacterData->TargetZoomLength, CharacterData->MinZoomLength, CharacterData->MaxZoomLength);
      ZoomSpeed = CharacterData->ZoomSpeed;
      SmoothedZoomLength = TargetZoomLength;

      UE_LOG(LogGSystem, Log, TEXT("캐릭터 데이터 에셋 로드 성공. 점프력: %f"), CharacterData->JumpZVelocity);
   }

    SpringArmComp->TargetArmLength = TargetZoomLength;
}

void AGuestCharacter::PossessedBy(AController* NewController)
{
   Super::PossessedBy(NewController);

   if (GuestAbilitySystemComponent)
   {
      GuestAbilitySystemComponent->InitAbilityActorInfo(this, this);
   }

   ensureMsgf(!CharacterGasData.IsNull(), TEXT("캐릭터 GAS 데이터 할당 안됨"));

   if (UGCharacterGASData* LoadedData = CharacterGasData.LoadSynchronous())
   {
      LoadedData->GiveToASC(GuestAbilitySystemComponent);
   }

   // GiveToASC 이후 — Attribute 초기값이 설정된 뒤 바인딩
   if (PawnUIComponent)
   {
      PawnUIComponent->InitializeWithASC(GuestAbilitySystemComponent);
   }

   // Dead Tag 이벤트 등록 — 사망 감지
   if (GuestAbilitySystemComponent)
   {
      GuestAbilitySystemComponent->RegisterGameplayTagEvent(
         GuestGameplayTags::TAG_State_Dead,
         EGameplayTagEventType::NewOrRemoved)
         .AddUObject(this, &AGuestCharacter::OnDeadTagChanged);
   }
}

void AGuestCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 수평(0도)에서 MinViewPitch(제일 아래) 또는 MaxViewPitch(제일 위)로 갈수록 목표 길이를
    // 점점 줄여서, SpringArm이 지면에 닿아 콜리전 트레이스로 확 당겨지는 것을 미리 방지한다.
    // 위/아래로 당기는 정도가 다른 건(Down 150 / Up 300) 아래는 발밑을 보는 정도라 바짝
    // 당겨도 되지만, 위는 세게 당기면 캐릭터 코앞 풀숲 등에 파묻히기 때문이다.
    // 카메라를 들면 팔 길이 0(1인칭)을 목표로 삼는다. 휠로 끝까지 당긴 것과 같은 경로를 타므로
    // 소켓 오프셋·메시 숨김 같은 1인칭 전환 연출이 그대로 따라온다. 휠 줌 값(TargetZoomLength)은
    // 건드리지 않아서, 카메라를 내리면 원래 거리로 돌아간다.
    const bool bPhotoAiming = CameraComponent && CameraComponent->IsAiming();
    if (bPhotoAiming)
    {
       // 메뉴·대화·나레이션이 뜨면 카메라를 내린다. 화면에 가려진 채 조준 상태가 남으면 안 된다.
       const UGuestUISubsystem* UISubsystem = UGuestUISubsystem::Get(this);
       if (UISubsystem && UISubsystem->IsAnyScreenOpen())
       {
          CameraComponent->EndAim();
       }
    }
    const float DesiredZoomLength = bPhotoAiming ? 0.0f : TargetZoomLength;
    PhotoAimBlend = FMath::FInterpTo(PhotoAimBlend, bPhotoAiming ? 1.0f : 0.0f, DeltaTime, AimBlendSpeed);

    const float ControlPitch = FRotator::NormalizeAxis(GetControlRotation().Pitch);
    float PitchAdjustedTargetLength = DesiredZoomLength;
    if (ControlPitch < 0.0f)
    {
       const float DownAlpha = FMath::GetMappedRangeValueClamped(
          FVector2D(0.0f, MinViewPitch), FVector2D(1.0f, 0.0f), ControlPitch);
       PitchAdjustedTargetLength = FMath::Lerp(FMath::Min(MinArmLengthWhenLookingDown, DesiredZoomLength), DesiredZoomLength, DownAlpha);
    }
    else if (ControlPitch > 0.0f)
    {
       const float UpAlpha = FMath::GetMappedRangeValueClamped(
          FVector2D(0.0f, MaxViewPitch), FVector2D(1.0f, 0.0f), ControlPitch);
       PitchAdjustedTargetLength = FMath::Lerp(FMath::Min(MinArmLengthWhenLookingUp, DesiredZoomLength), DesiredZoomLength, UpAlpha);
    }

    if (!FMath::IsNearlyEqual(SpringArmComp->TargetArmLength, PitchAdjustedTargetLength, 0.1f))
    {
       SpringArmComp->TargetArmLength = FMath::FInterpTo(SpringArmComp->TargetArmLength, PitchAdjustedTargetLength, DeltaTime, ZoomSpeed);
    }

    // FPS 전환 연출(소켓 오프셋/FOV/메시 숨김)은 플레이어가 실제로 의도한 줌 거리(TargetZoomLength) 기준으로
    // 판단하되, TargetZoomLength 자체는 휠 한 번에 ZoomStep만큼 즉시 점프하므로 그대로 쓰면 뚝뚝 끊겨 보임.
    // 부드럽게 뒤따라가는 SmoothedZoomLength를 통해서만 계산.
    SmoothedZoomLength = FMath::FInterpTo(SmoothedZoomLength, DesiredZoomLength, DeltaTime, ZoomSpeed);
    float FpsAlpha = FMath::GetMappedRangeValueClamped(FVector2D(0.0f, 450.0f), FVector2D(0.0f, 1.0f), SmoothedZoomLength);

    SpringArmComp->SocketOffset.Y = FMath::Lerp(0.0f, 75.0f, FpsAlpha);
    SpringArmComp->SocketOffset.Z = FMath::Lerp(0.0f, 140.0f, FpsAlpha);

    if (SmoothedZoomLength < 50.0f)
    {
       SpringArmComp->bDoCollisionTest = false;
    }
    else
    {
       SpringArmComp->bDoCollisionTest = true;
    }

    float TargetFOV = FMath::Lerp(100.0f, 90.0f, FpsAlpha);
    if (CameraComponent && PhotoAimBlend > KINDA_SMALL_NUMBER)
    {
       TargetFOV = FMath::Lerp(TargetFOV, CameraComponent->GetAimFOV(), PhotoAimBlend);
    }
    CameraComp->SetFieldOfView(TargetFOV);

    if (SmoothedZoomLength < 20.0f)
    {
       if (GetMesh()) GetMesh()->SetOwnerNoSee(true);
    }
    else
    {
       if (GetMesh()) GetMesh()->SetOwnerNoSee(false);
    }
}

void AGuestCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UGuestInputComponent* GIC = CastChecked<UGuestInputComponent>(PlayerInputComponent))
    {
       if (UInputAction* RawMove = Cast<UInputAction>(IA_Move.Get()))
       {
          GIC->BindAction(RawMove, ETriggerEvent::Triggered, this, &AGuestCharacter::MoveAction);
       }

       if (UInputAction* RawLook = Cast<UInputAction>(IA_Look.Get()))
       {
          GIC->BindAction(RawLook, ETriggerEvent::Triggered, this, &AGuestCharacter::LookAction);
       }

       if (UInputAction* RawJump = Cast<UInputAction>(IA_Jump.Get()))
       {
          GIC->BindAction(RawJump, ETriggerEvent::Started, this, &AGuestCharacter::JumpAction);
          GIC->BindAction(RawJump, ETriggerEvent::Completed, this, &ACharacter::StopJumping); 
       }
       
       if (IA_DigicamShutter)
       {
          GIC->BindAction(IA_DigicamShutter, ETriggerEvent::Started, this, &AGuestCharacter::DigicamShutterAction);
       }

       if (IA_DigicamTravel)
       {
          GIC->BindAction(IA_DigicamTravel, ETriggerEvent::Started, this, &AGuestCharacter::DigicamTravelAction);
       }

       if (IA_DigicamToggle)
       {
          GIC->BindAction(IA_DigicamToggle, ETriggerEvent::Started, this, &AGuestCharacter::DigicamToggleAction);
       }

       if (IA_PhotoAim)
       {
          GIC->BindAction(IA_PhotoAim, ETriggerEvent::Started, this, &AGuestCharacter::PhotoAimAction);
       }

       if (IA_Zoom)
       {
          GIC->BindAction(IA_Zoom, ETriggerEvent::Triggered, this, &AGuestCharacter::ZoomAction);
       }

       if (IA_FreeLook)
       {
          GIC->BindAction(IA_FreeLook, ETriggerEvent::Started, this, &AGuestCharacter::FreeLookStart);
          GIC->BindAction(IA_FreeLook, ETriggerEvent::Completed, this, &AGuestCharacter::FreeLookEnd);
       }

       if (IA_Sprint)
       {
          GIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AGuestCharacter::StartSprinting);
          GIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AGuestCharacter::StopSprinting);
       }

       if (IA_Crouch)
       {
          GIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &AGuestCharacter::StartCrouch);
          GIC->BindAction(IA_Crouch, ETriggerEvent::Completed, this, &AGuestCharacter::EndCrouch);
       }
       
       if (IA_ToggleInventory)
       {
          GIC->BindAction(IA_ToggleInventory, ETriggerEvent::Started, this, &AGuestCharacter::ToggleInventoryAction);
       }

       if (IA_ConfirmPlacement)
       {
          GIC->BindAction(IA_ConfirmPlacement, ETriggerEvent::Started, this, &AGuestCharacter::ConfirmPlacementAction);
       }

       if (IA_CancelPlacement)
       {
          GIC->BindAction(IA_CancelPlacement, ETriggerEvent::Started, this, &AGuestCharacter::CancelPlacementAction);
       }
       ensureMsgf(GAbilityInputConfigData, TEXT("캐릭터에 어빌리티 인풋 구성 데이터 할당 안됨"));
       
       GIC->BindAbilityInputAction(GAbilityInputConfigData,this, &ThisClass::AbilityInputPressed, &ThisClass::AbilityInputReleased);
    }
}

void AGuestCharacter::MoveAction(const FInputActionValue& Value)
{
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
       const FRotator Rotation = Controller->GetControlRotation();
       const FRotator YawRotation(0, Rotation.Yaw, 0);

       const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
       const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

       AddMovementInput(ForwardDirection, MovementVector.Y);
       AddMovementInput(RightDirection, MovementVector.X);
    }
}

void AGuestCharacter::LookAction(const FInputActionValue& Value)
{
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    // 줌을 당기면 같은 마우스 움직임에 화면이 배율만큼 더 크게 흔들린다. 배율로 나눠 체감을 맞춘다.
    if (CameraComponent && CameraComponent->IsAiming())
    {
       LookAxisVector /= CameraComponent->GetAimZoomFactor();
    }

    if (Controller != nullptr)
    {
       AddControllerYawInput(LookAxisVector.X);
       AddControllerPitchInput(LookAxisVector.Y);
       // 피치 클램프는 AGuestPlayerController::UpdateRotation에서 처리.
       // AddControllerPitchInput은 즉시 반영이 아니라 RotationInput에 누적됐다가
       // 컨트롤러의 UpdateRotation에서 ControlRotation에 반영되므로, 여기서 바로
       // GetControlRotation()을 읽어 클램프해봐야 그 프레임엔 적용 전 값이라 무의미함.
    }
}

void AGuestCharacter::JumpAction(const FInputActionValue& Value)
{
    Jump();
    UE_LOG(LogGSystem, Log, TEXT("점프 실행"));
}


#pragma region Digicam
void AGuestCharacter::DigicamShutterAction(const FInputActionValue& Value)
{
    if (DigicamComponent)
    {
       UE_LOG(LogGSystem, Log, TEXT("디카 셔터 눌림 — 촬영"));
       DigicamComponent->HandleShutter();
    }
}

void AGuestCharacter::DigicamTravelAction(const FInputActionValue& Value)
{
    if (DigicamComponent)
    {
       UE_LOG(LogGSystem, Log, TEXT("디카 이동 키 눌림"));
       DigicamComponent->HandleTravel();
    }
}

void AGuestCharacter::DigicamToggleAction(const FInputActionValue& Value)
{
    UGuestUISubsystem* UISubsystem = UGuestUISubsystem::Get(this);
    if (!UISubsystem || !DigicamComponent) return;

    // 카메라를 든 채 메뉴를 열면 조준 상태가 메뉴 뒤에 남는다 — 먼저 내린다
    if (CameraComponent)
    {
        CameraComponent->EndAim();
    }

    // 디지캠의 아이템 탭은 인벤토리를 디지캠 위에 쌓는다. 그 상태에서 맨 위 화면만 보고 열림 여부를 판단하면
    // 디지캠이 닫혀 있다고 착각해 하나를 더 올리게 되고, 두 화면이 번갈아 드러날 뿐 게임으로 돌아가지 못한다.
    // 디지캠이 스택 어디에든 있으면 "열려 있음"으로 보고 메뉴를 통째로 닫는다.
    if (UISubsystem->IsWidgetInStack(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_Digicam))
    {
        UISubsystem->ClearStack(GuestGameplayTags::TAG_WidgetStack_GameMenu);
        DigicamComponent->DeactivateDigicam();
        return;
    }

    // 인벤토리만 따로 떠 있었다면 그 자리를 디지캠으로 바꾼다
    UISubsystem->ToggleWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_Digicam, GuestGameplayTags::TAG_Widget_Inventory);
    DigicamComponent->ActivateDigicam();
}
#pragma endregion

void AGuestCharacter::PhotoAimAction(const FInputActionValue& Value)
{
    if (!CameraComponent) return;

    if (CameraComponent->IsAiming())
    {
        CameraComponent->EndAim();
        return;
    }

    // 같은 키(우클릭)가 배치 취소도 맡는다. 배치 중에는 그쪽이 우선이다.
    if (ItemPlacementComponent && ItemPlacementComponent->IsPlacementActive()) return;

    // 메뉴가 떠 있어도 게임 입력은 들어온다 — 화면이 열려 있을 때는 들지 않는다
    const UGuestUISubsystem* UISubsystem = UGuestUISubsystem::Get(this);
    if (UISubsystem && UISubsystem->IsAnyScreenOpen()) return;

    CameraComponent->BeginAim();
}

void AGuestCharacter::HandlePhotoAimChanged(bool bAiming)
{
    // 카메라를 들면 몸이 시선을 따라 돈다. 평상시처럼 이동 방향으로 몸을 돌리면
    // 옆걸음으로 구도를 잡을 때마다 화면이 돌아가 버린다.
    if (bAiming)
    {
        bIsFreeLooking = false;
    }
    bUseControllerRotationYaw = bAiming;
    GetCharacterMovement()->bOrientRotationToMovement = !bAiming;

    // 1인칭에서는 조종 방향이 곧 렌즈 방향이어야 한다. 3인칭용으로 숙여 둔 각도를 펴되,
    // 그만큼 조종 피치를 옮겨서 화면이 덜컥 들리지 않게 한다 (내릴 때는 반대로).
    if (CameraComp && !FMath::IsNearlyZero(DefaultCameraPitch))
    {
        CameraComp->SetRelativeRotation(FRotator(bAiming ? 0.0f : DefaultCameraPitch, 0.0f, 0.0f));

        if (Controller)
        {
            FRotator ControlRot = Controller->GetControlRotation();
            const float Shift = bAiming ? DefaultCameraPitch : -DefaultCameraPitch;
            ControlRot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(ControlRot.Pitch) + Shift, GetMinViewPitch(), GetMaxViewPitch());
            Controller->SetControlRotation(ControlRot);
        }
    }
}

float AGuestCharacter::GetMinViewPitch() const
{
    return (CameraComponent && CameraComponent->IsAiming()) ? AimMinViewPitch : MinViewPitch;
}

float AGuestCharacter::GetMaxViewPitch() const
{
    return (CameraComponent && CameraComponent->IsAiming()) ? AimMaxViewPitch : MaxViewPitch;
}

#pragma region Zoom, FreeLook
void AGuestCharacter::ZoomAction(const FInputActionValue& Value)
{
   float ZoomInput = Value.Get<float>();

   // 카메라를 든 동안 휠은 렌즈 줌이다
   if (CameraComponent && CameraComponent->IsAiming())
   {
      CameraComponent->AdjustAimZoom(ZoomInput);
      return;
   }
    
   if (CharacterData)
   {
      TargetZoomLength -= (ZoomInput * CharacterData->ZoomStep);
      TargetZoomLength = FMath::Clamp(TargetZoomLength, CharacterData->MinZoomLength, CharacterData->MaxZoomLength);
   }
}

void AGuestCharacter::FreeLookStart(const FInputActionValue& Value)
{
    // 카메라를 든 동안에는 시선이 곧 조준이라 자유 시점이 따로 없다
    if (CameraComponent && CameraComponent->IsAiming()) return;

    bIsFreeLooking = true;
    bUseControllerRotationYaw = false;
    G_LOG(TEXT("자유 시점 시작!")); 
}

void AGuestCharacter::FreeLookEnd(const FInputActionValue& Value)
{
    if (!bIsFreeLooking) return;
    bIsFreeLooking = false;

    if (Controller != nullptr)
    {
       float CharacterYaw = GetActorRotation().Yaw;
       FRotator ResetRotation = FRotator(Controller->GetControlRotation().Pitch, CharacterYaw, 0.0f);
       Controller->SetControlRotation(ResetRotation);
    }

    G_LOG(TEXT("자유 시점 종료~"));
}
#pragma endregion

#pragma region MovementSpeed
float AGuestCharacter::GetMovementSpeed() const
{
    return GetVelocity().Size2D();
}
#pragma endregion

#pragma region Sprint
void AGuestCharacter::StartSprinting()
{
    if (GetCharacterMovement() && CharacterData)
    {
       GetCharacterMovement()->MaxWalkSpeed = CharacterData->SprintSpeed;
       UE_LOG(LogGSystem, Warning, TEXT("달리기 시작: 현재 속도 %f"), CharacterData->SprintSpeed);
    }
}

void AGuestCharacter::StopSprinting()
{
    if (GetCharacterMovement() && CharacterData)
    {
       GetCharacterMovement()->MaxWalkSpeed = CharacterData->WalkSpeed;
       UE_LOG(LogGSystem, Warning, TEXT("달리기 중지: 현재 속도 %f"), CharacterData->WalkSpeed);
    }
}


#pragma endregion

#pragma region Crouch
void AGuestCharacter::StartCrouch(const FInputActionValue& Value)
{
    Crouch();
    UE_LOG(LogGSystem, Log, TEXT("캐릭터 조작: 앉기 상태 진입"));
}

void AGuestCharacter::EndCrouch(const FInputActionValue& Value)
{
    UnCrouch();
    UE_LOG(LogGSystem, Log, TEXT("캐릭터 조작: 앉기 상태 해제"));
}
#pragma endregion
#pragma region Inventory
void AGuestCharacter::ToggleInventoryAction(const FInputActionValue& Value)
{
   if (UGuestUISubsystem* UISubsystem = UGuestUISubsystem::Get(this))
   {
      // 디지캠 위에서 열면 아이템 탭과 똑같이 그 위에 쌓이고, 닫으면 디지캠으로 돌아간다
      UISubsystem->ToggleWidget(GuestGameplayTags::TAG_WidgetStack_GameMenu, GuestGameplayTags::TAG_Widget_Inventory);
   }
}

void AGuestCharacter::ConfirmPlacementAction(const FInputActionValue& Value)
{
   if (ItemPlacementComponent && ItemPlacementComponent->IsPlacementActive())
   {
      ItemPlacementComponent->ConfirmPlacement();
   }
}

void AGuestCharacter::CancelPlacementAction(const FInputActionValue& Value)
{
   if (ItemPlacementComponent && ItemPlacementComponent->IsPlacementActive())
   {
      ItemPlacementComponent->CancelPlacement();
   }
}
#pragma endregion

UAbilitySystemComponent* AGuestCharacter::GetAbilitySystemComponent() const
{
   return GuestAbilitySystemComponent;
}

void AGuestCharacter::AbilityInputPressed(FGameplayTag InputTag)
{
   GuestAbilitySystemComponent->OnAbilityPressed(InputTag);
}

void AGuestCharacter::AbilityInputReleased(FGameplayTag InputTag)
{
   GuestAbilitySystemComponent->OnAbilityReleased(InputTag);
}

void AGuestCharacter::OnDeadTagChanged(const FGameplayTag Tag, int32 NewCount)
{
   // NewOrRemoved: Count 0→1 시 한 번만 발화
   if (NewCount > 0)
   {
      HandleDeath();
   }
}

void AGuestCharacter::HandleDeath()
{
   // 이동 / 입력 정지
   GetCharacterMovement()->DisableMovement();
   if (APlayerController* PC = Cast<APlayerController>(GetController()))
   {
      DisableInput(PC);
   }

   // 콜리전 비활성화
   SetActorEnableCollision(false);

   // 주점으로 돌려보낸다 (2026-08-26 확정).
   // 바로 옮기면 죽은 것을 볼 새가 없으므로 잠깐 두었다가 넘긴다.
   //
   // 아이템 손실은 만들지 않는다 — 일반 아이템은 잃고 퀘스트 아이템은 잃지 않는 것이
   // 원칙이지만, 데모에서 잃을 일반 아이템이 없고 사진은 퀘스트 아이템이다.
   FTimerHandle Handle;
   GetWorldTimerManager().SetTimer(Handle, this, &AGuestCharacter::ReturnToTavern, DeathReturnDelay, false);

   // 사망 몽타주 / GameOver UI는 Blueprint에서 처리
}

void AGuestCharacter::ReturnToTavern()
{
   UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
   if (!GI) return;

   UGSpacetimeSubsystem* SpacetimeSys = GI->GetSubsystem<UGSpacetimeSubsystem>();
   if (!SpacetimeSys) return;

   // Locked도 받는다. 주점은 진행도 1을 요구하는데 그 전에 죽으면 돌아갈 곳이 없어진다.
   FSpacetimeData Data;
   if (SpacetimeSys->SearchSpacetime(TavernYear, TavernAreaCode, Data) == ESpacetimeSearchResult::NoMatch)
   {
      G_WARN(TEXT("사망 복귀 실패: 주점 좌표(%d/%d)를 찾지 못했습니다."), TavernYear, TavernAreaCode);
      return;
   }

   G_LOG(TEXT("사망 — 주점으로 돌아갑니다."));
   SpacetimeSys->ExecuteTravelIgnoringLock(Data);
}
