// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/UI/Base/GuestCommonButton.h"
#include "Guest/Sound/GuestAudioDataAsset.h"
#include "Guest/Sound/GuestSoundSubsystem.h"
#include "Guest/Sound/GuestSoundTags.h"
#include "CommonTextBlock.h"

UGuestCommonButton::UGuestCommonButton()
{
	// 미리 정의해둔 UI 사운드 태그를 기본값으로 세팅.
	HoverSoundTag = GuestSoundTags::TAG_Sound_Event_UI_ButtonHover;
	ClickSoundTag = GuestSoundTags::TAG_Sound_Event_UI_ButtonClick;
}

// ─────────────────────────────────────────────────────────
// 라벨
// ─────────────────────────────────────────────────────────

void UGuestCommonButton::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너 미리보기와 런타임 모두 같은 경로로 라벨을 넣는다.
	if (Txt_Label)
	{
		Txt_Label->SetText(ButtonText);
	}
}

void UGuestCommonButton::SetButtonText(const FText& InText)
{
	ButtonText = InText;
	if (Txt_Label)
	{
		Txt_Label->SetText(ButtonText);
	}
}

// ─────────────────────────────────────────────────────────
// UCommonButtonBase 인터페이스
// ─────────────────────────────────────────────────────────

void UGuestCommonButton::NativeOnHovered()
{
	Super::NativeOnHovered();
	PlaySound(HoverSoundTag);
}

void UGuestCommonButton::NativeOnClicked()
{
	Super::NativeOnClicked();
	PlaySound(ClickSoundTag);
}

// ─────────────────────────────────────────────────────────
// 내부 헬퍼
// ─────────────────────────────────────────────────────────

void UGuestCommonButton::PlaySound(const FGameplayTag& SoundTag)
{
	// AudioDataAsset 또는 태그가 없으면 스킵.
	if (!IsValid(AudioDataAsset) || !SoundTag.IsValid()) return;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGuestSoundSubsystem* SndSys = GI->GetSubsystem<UGuestSoundSubsystem>())
		{
			SndSys->PlayGlobalSound(SoundTag, AudioDataAsset);
		}
	}
}