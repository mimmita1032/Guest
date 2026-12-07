// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Guest/Data/DataTable/GDialogueTypes.h"
#include "GDialogueDataAsset.generated.h"

class UDataTable;

/**
 * NPC별 대화 데이터 에셋.
 * 바 손님 NPC(ABarCustomerNPC)와 일반 월드 NPC(AGuestNPCBase) 공통 사용.
 *
 * 에디터에서 생성 후 NPC의 DialogueAsset 슬롯에 할당.
 * DialogueTable에 FDialogueNode 타입 DataTable을 연결하고 StartNodeID를 지정.
 */
UCLASS(BlueprintType)
class GUEST_API UGDialogueDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 조건부 진입점. 위에서부터 훑어 조건이 맞는 첫 항목에서 대화를 시작한다.
	 * 맞는 것이 없으면 StartNodeID로 간다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	TArray<FDialogueEntryPoint> EntryPoints;

	/** 맞는 진입점이 없을 때의 시작 노드 ID (DataTable Row Name). 보통 첫 만남. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	FName StartNodeID;

	/** FDialogueNode 타입 DataTable. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UDataTable> DialogueTable;

	/** 지금 퀘스트 상태에서 대화를 시작할 노드 ID. */
	FName ResolveStartNodeID(const UObject* WorldContextObject) const;

	/** NodeID에 해당하는 노드를 반환한다. 없으면 nullptr. */
	const FDialogueNode* FindNode(FName NodeID) const;
};
