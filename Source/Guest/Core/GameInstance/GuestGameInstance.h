#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Guest/Save/GuestSaveGame.h"
#include "GuestGameInstance.generated.h"
UCLASS()



class GUEST_API UGuestGameInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	virtual void Init() override;
	virtual void Shutdown() override;
	
	/** 슬롯에서 읽고, 같은 맵이면 즉시 적용 / 다른 맵이면 OpenLevel 후 적용 */
	void RequestLoadFromSlot(const FString& SlotName, int32 UserIndex = 0);

	/** 현재 맵·플레이어 위치·진행 상태를 슬롯에 저장한다. 저장 내용을 정하는 곳은 여기 하나다 */
	bool SaveToSlot(const FString& SlotName, int32 UserIndex = 0);

	/** 인벤토리·GAS를 들고 다른 레벨로 넘어간다. 문·시공간 이동 등 세이브가 아닌 모든 레벨 전환이 이 함수를 쓴다 */
	void TravelToLevel(FName LevelName);

	/**
	 * 배치가 끝난 지점을 기억한다.
	 * 레벨 액터가 들고 있으면 맵을 다시 열 때 사라지므로,
	 * 맵 전환과 무관하게 살아 있는 GameInstance가 대신 들고 있는다.
	 */
	void MarkPointPlaced(FName PlacementID);
	bool IsPointPlaced(FName PlacementID) const;

	/**
	 * 한 번만 재생해야 하는 연출을 기억한다.
	 * 배치 지점과 같은 이유다 — 레벨 액터는 맵을 다시 열 때마다 새로 만들어진다.
	 */
	bool TryMarkPlayedOnce(FName EventID);

	void ExportPlacementSaveData(TArray<FName>& OutPlacedIDs) const;
	void ImportPlacementSaveData(const TArray<FName>& InPlacedIDs);

	/** 세이브/로드가 아닌 레벨 전환(디지캠 시공간 이동 등) 직전에 호출 — 위치는 새 레벨 기준 그대로 두고 인벤토리/GAS만 다음 맵으로 이어붙임 */
	void CarryPlayerStateAcrossTravel();

protected:
	void OnPostLoadMapWithWorld(UWorld* LoadedWorld);
	
	FDelegateHandle PostLoadMapDelegateHandle;
	
	bool bPendingApplyPlayerWorld = false;
	FGuestPlayerWorldState PendingPlayerWorld;
	
private:
	// 폰이 들고 있는 상태(GAS·인벤토리)를 세이브 오브젝트에 담는다 — 저장과 레벨 전환이 같이 쓴다
	static void CapturePlayerState(APawn* Pawn, UGuestSaveGame* SaveObject);

	// CapturePlayerState의 반대 방향
	void ApplyPlayerState(APawn* Pawn, const UGuestSaveGame* SaveObject);

	// GAS 어트리뷰트(체력/배터리)를 세이브 데이터에서 복원
	static void RestoreGASAttributes(APawn* Pawn, const UGuestSaveGame* SaveObject);

	// 배치가 끝난 지점 ID 모음. 맵을 옮겨 다녀도 유지된다.
	TSet<FName> PlacedPointIDs;

	// 이미 재생한 1회성 연출 ID
	TSet<FName> PlayedOnceIDs;

	// 인벤토리 복원 + 사진 스냅샷 재생성을 한 묶음으로 처리.
	// 사진이 인벤토리 아이템이라 둘은 항상 함께 가야 하므로 호출부를 분리하지 않는다.
	void RestoreInventory(APawn* Pawn, const UGuestSaveGame* SaveObject);
	// 맵 전환 시 GAS 복원에 쓸 세이브 오브젝트 임시 보관
	UPROPERTY()
	TObjectPtr<UGuestSaveGame> PendingSaveObject;
};