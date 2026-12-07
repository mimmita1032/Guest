// GuestSoundSubsystem.h
#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"

class UGuestAudioDataAsset;
#include "GuestSoundSubsystem.generated.h"

UCLASS()
class GUEST_API UGuestSoundSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    // 전역 사운드 실행 (State & Global RTPC 위주)
    UFUNCTION(BlueprintCallable, Category = "Guest|Audio")
    void PlayGlobalSound(FGameplayTag Tag, const UGuestAudioDataAsset* DataAsset);

    /** 월드에 속한 아무 객체에서나 사운드 서브시스템을 얻는다. 게임 인스턴스가 없으면 nullptr */
    static UGuestSoundSubsystem* Get(const UObject* WorldContextObject);

    /** UI 버튼 클릭음. 위젯마다 같은 재생 코드를 들고 있지 않도록 한곳에 둔다 */
    static void PlayUIClick(const UObject* WorldContextObject, const UGuestAudioDataAsset* DataAsset);
};

