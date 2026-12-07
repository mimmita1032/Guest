// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GDialogueTypes.generated.h"

/** 대화 선택지 하나. */
USTRUCT(BlueprintType)
struct FDialogueChoice
{
	GENERATED_BODY()

	/** 플레이어에게 보여지는 선택지 텍스트. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText ChoiceText;

	/** 이 선택지 선택 시 이동할 노드 ID. NAME_None = 대화 종료. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NextNodeID;

	/** 이 선택지 표시 조건 ID (퀘스트 플래그 등). 비어있으면 항상 표시. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName ConditionID;
};

/**
 * 대화 진입점 하나. 말을 걸 때마다 위에서부터 훑어 조건이 맞는 첫 항목의 노드에서 시작한다.
 * 같은 NPC라도 퀘스트 진행에 따라 첫마디가 달라야 하기 때문이다.
 */
USTRUCT(BlueprintType)
struct FDialogueEntryPoint
{
	GENERATED_BODY()

	/** 이 진입점을 쓸 조건. 문법은 UGQuestSubsystem::IsConditionMet 참고. 비어있으면 항상 참. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName ConditionID;

	/** 조건이 맞을 때 시작할 노드 ID. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NodeID;
};

/**
 * 대화 노드 하나. DataTable Row Name = NodeID.
 *
 * 플레이어가 고를 수 있는 것은 언제나 선택지 목록 한 곳에 나온다.
 * Choices가 있으면: 조건이 맞는 선택지들. NextNodeID 무시.
 * Choices가 비어있으면: PlayerResponseText 한 줄이 선택지 자리에 나오고, 누르면 NextNodeID로 간다.
 * NextNodeID == NAME_None: 대화 종료.
 */
USTRUCT(BlueprintType)
struct FDialogueNode : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText DialogueText;

	/** 선택지 없을 때 다음 노드 ID. NAME_None = 대화 종료. Choices가 있으면 무시됨. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NextNodeID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FDialogueChoice> Choices;

	/**
	 * Choices가 없을 때 선택지 자리에 나오는 플레이어 응답 한 줄.
	 * 비어있으면 "계속"(다음 노드가 있을 때) 또는 "대화 종료"가 나온다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText PlayerResponseText;

	/** 이 노드 도달 시 퀘스트 서브시스템에 전달할 이벤트 ID. 비어있으면 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quest")
	FName QuestEventID;

	/**
	 * 이 노드 도달 시 달성 처리할 Talk 목표 ID. 비어있으면 없음.
	 *
	 * NPC가 아니라 노드가 들고 있는다. 같은 NPC라도 트리거로 다가가면 바 대화,
	 * E를 누르면 NPC 대화로 열리는데, 목표를 NPC에 두면 한쪽 경로에서만 발화한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Quest")
	FName TalkObjectiveID;
};
