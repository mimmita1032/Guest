// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Guest/UI/Base/GuestActivatableBase.h"
#include "Guest/Data/DataTable/GDialogueTypes.h"
#include "GuestDialogueWidgetBase.generated.h"

class UCommonTextBlock;
class UVerticalBox;
class UGDialogueDataAsset;
class UGDialogueChoiceWidget;

/**
 * 대화 위젯 공통 베이스.
 * GBarDialogueWidget (바 모드)과 GuestNPCDialogueWidget (스카이림 스타일) 공통 로직.
 *
 * DataTable(FDialogueNode)을 읽어 노드 순서대로 진행한다.
 * 플레이어가 누를 수 있는 것은 전부 Box_Choices 한 곳에 UGDialogueChoiceWidget으로 나온다 —
 * 선택지가 여럿이든, 응답 한 줄이든, "계속"·"대화 종료"든 같은 자리·같은 모양이다.
 *
 * 필수 BindWidget (WBP에서 구성):
 *  - Text_SpeakerName   : 화자 이름
 *  - Text_DialogueLine  : 대사 본문
 *  - Box_Choices        : 플레이어 응답 컨테이너 VerticalBox
 */
UCLASS(Abstract)
class GUEST_API UGuestDialogueWidgetBase : public UGuestActivatableBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	/** 서브클래스 NativeOnActivated에서 호출. 세션 초기화 후 첫 노드 표시. */
	void StartDialogueSession(UGDialogueDataAsset* InAsset);

	/** 서브클래스 NativeOnDeactivated에서 호출. 세션 상태 초기화. */
	void ResetDialogueSession();

	UPROPERTY()
	TObjectPtr<UGDialogueDataAsset> CurrentDialogueAsset;

	FName CurrentNodeID;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Text_SpeakerName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> Text_DialogueLine;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> Box_Choices;

	/** 선택지 버튼 위젯 클래스. WBP 에디터에서 WBP_DialogueChoice 지정. */
	UPROPERTY(EditAnywhere, Category = "Dialogue")
	TSubclassOf<UGDialogueChoiceWidget> ChoiceWidgetClass;

	/**
	 * 대사 본문 줄바꿈 기준 폭(px). 0이면 부모 슬롯이 준 폭에서 접는다.
	 * 부모가 폭을 안 잡아주는 배치라 전체화면에서 잘린다면 여기에 폭을 직접 준다.
	 */
	UPROPERTY(EditAnywhere, Category = "Dialogue|Layout", meta = (ClampMin = "0.0"))
	float DialogueWrapTextAt = 0.f;

	void ShowCurrentNode();
	void PopulateChoices(const FDialogueNode& Node);
	void AddChoiceEntry(const FText& Label, FName NextNodeID);
	void AdvanceTo(FName NextNodeID);

	void OnChoiceSelected(FName NextNodeID);
};
