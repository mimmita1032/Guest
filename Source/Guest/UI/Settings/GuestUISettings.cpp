// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/UI/Settings/GuestUISettings.h"
#include "Guest/Utils/GLog.h"

UGuestUISettings::UGuestUISettings()
{
    CategoryName = TEXT("Game");
    SectionName  = TEXT("Guest UI Settings");
}

TSoftClassPtr<UUserWidget> UGuestUISettings::FindWidgetClassByTag(const FGameplayTag& Tag) const
{
    for (const FGuestWidgetMapping& Mapping : WidgetMappings)
    {
        if (Mapping.WidgetTag == Tag)
        {
            return Mapping.WidgetClass;
        }
    }

    UE_LOG(LogGSystem, Warning, TEXT("[GuestUI] Tag '%s' 에 매핑된 위젯 클래스 없음. DefaultGame.ini 확인."),
        *Tag.ToString());
    return nullptr;
}
