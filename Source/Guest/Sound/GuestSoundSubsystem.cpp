// GuestSoundSubsystem.cpp
#include "GuestSoundSubsystem.h"
#include "GuestAudioDataAsset.h"
#include "AkGameplayStatics.h"
#include "Guest/Sound/GuestSoundTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"

UGuestSoundSubsystem* UGuestSoundSubsystem::Get(const UObject* WorldContextObject)
{
    const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
    const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    return GameInstance ? GameInstance->GetSubsystem<UGuestSoundSubsystem>() : nullptr;
}

void UGuestSoundSubsystem::PlayUIClick(const UObject* WorldContextObject, const UGuestAudioDataAsset* DataAsset)
{
    if (UGuestSoundSubsystem* SoundSys = Get(WorldContextObject))
    {
        SoundSys->PlayGlobalSound(GuestSoundTags::TAG_Sound_Event_UI_ButtonClick, DataAsset);
    }
}

void UGuestSoundSubsystem::PlayGlobalSound(FGameplayTag Tag, const UGuestAudioDataAsset* DataAsset)
{
    if (!DataAsset) return;

    if (const FGuestAudioAction* Action = DataAsset->FindAction(Tag))
    {
        // 1. State 설정 (UAkGameplayStatics 소스코드 시그니처 준수)
        for (UAkStateValue* State : Action->States)
        {
            if (State)
            {
                // 소스코드 확인 결과: SetState는 State 객체 하나만 인자로 받습니다.
                UAkGameplayStatics::SetState(State);
            }
        }

        // 2. Global RTPC 설정
        for (const auto& RTPCPair : Action->RTPCs)
        {
            if (RTPCPair.Key)
            {
                UAkGameplayStatics::SetRTPCValue(RTPCPair.Key, RTPCPair.Value, 0, nullptr);
            }
        }

        // 3. UI/Global Event 실행
        if (Action->Event)
        {
            UAkGameplayStatics::PostEvent(Action->Event, nullptr, 0, FOnAkPostEventCallback(), false);
        }
    }
}