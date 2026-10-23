// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "GameplayTagContainer.h"
#include "GuestCommonButton.generated.h"

class UGuestAudioDataAsset;
class UCommonTextBlock;

/**
 * UGuestCommonButton
 *
 * Wwise 사운드 시스템이 연동된 CommonUI 기본 버튼 클래스.
 * NativeOnHovered → Hover 사운드 재생.
 * NativeOnClicked → Click 사운드 재생.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class GUEST_API UGuestCommonButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:

	UGuestCommonButton();

	/** 버튼 라벨 텍스트를 바꾼다. WBP에 Txt_Label(CommonTextBlock)이 있을 때만 반영된다. */
	UFUNCTION(BlueprintCallable, Category = "Guest|Text")
	void SetButtonText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "Guest|Text")
	const FText& GetButtonText() const { return ButtonText; }

protected:

	//~ Begin UUserWidget Interface
	/** 디자이너·런타임 모두에서 ButtonText를 Txt_Label에 적용한다. */
	virtual void NativePreConstruct() override;
	//~ End UUserWidget Interface

	//~ Begin UCommonButtonBase Interface
	/** Hover 사운드 재생. */
	virtual void NativeOnHovered() override;
    
	/** Click 사운드 재생. */
	virtual void NativeOnClicked() override;
	//~ End UCommonButtonBase Interface

protected:

	/** 버튼에 표시할 라벨. 배치한 곳(메뉴 WBP)의 디테일 패널에서 바로 바꾼다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guest|Text", meta = (ExposeOnSpawn))
	FText ButtonText;

	/** 라벨 텍스트 블록. WBP_GuestCommonButton 트리에 같은 이름으로 둔다. 없으면 라벨 없는 버튼으로 동작한다. */
	UPROPERTY(BlueprintReadOnly, Category = "Guest|Text", meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> Txt_Label;

	/** 버튼 사운드 설정이 담긴 데이터 에셋. WBP 에디터에서 할당. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guest|Audio")
	TObjectPtr<UGuestAudioDataAsset> AudioDataAsset;

	/** Hover 시 재생할 사운드 태그. 기본값: TAG_Sound_Event_UI_ButtonHover. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guest|Audio")
	FGameplayTag HoverSoundTag;

	/** Click 시 재생할 사운드 태그. 기본값: TAG_Sound_Event_UI_ButtonClick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guest|Audio")
	FGameplayTag ClickSoundTag;

private:

	/** 공통 사운드 재생 헬퍼. */
	void PlaySound(const FGameplayTag& SoundTag);
};