// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GuestDataSettings.generated.h"

class UDataTable;

/**
 * 서브시스템이 시작할 때 읽는 데이터 테이블 위치.
 * 경로가 코드에 박혀 있으면 애셋을 옮길 때마다 빌드를 다시 해야 하고, 옮긴 사실을 리다이렉터도 따라가지 못한다.
 * 프로젝트 설정(게임 > Guest Data Settings)에서 바꾼다.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Guest Data Settings"))
class GUEST_API UGuestDataSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGuestDataSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// 퀘스트 정의 (FQuestData)
	UPROPERTY(config, EditAnywhere, Category = "Data Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath QuestDataTable;

	// 시공간 좌표 (FSpacetimeData)
	UPROPERTY(config, EditAnywhere, Category = "Data Tables", meta = (AllowedClasses = "/Script/Engine.DataTable"))
	FSoftObjectPath SpacetimeDataTable;

	UDataTable* LoadQuestDataTable() const;
	UDataTable* LoadSpacetimeDataTable() const;
};
