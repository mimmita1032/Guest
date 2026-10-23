# 게임 진행 흐름 (Game Progression)

이 문서는 게임 오프닝부터 실제 플레이 순서대로 어떤 일이 벌어지는지, 그리고 각 시점이 `StoryProgress`(`GQuestSubsystem`)의 몇 단계에 해당하는지를 정리한다.
목적: 만들어둔 시스템(퀘스트/대화/인벤토리/세이브 등)을 실제 플레이 가능한 한 줄기 경로로 연결하고, 아직 없는 기능을 이 문서 기준으로 파악한다.

## 사용법
- 확정된 진행 단계만 표에 채운다. 미정인 부분은 `TBD`로 남긴다.
- `StoryProgress` 값은 `FQuestData::RequiredStoryProgress` / `StoryProgressOnComplete`와 그대로 대응해야 한다.
- 구현 여부(구현됨 / 부분구현 / 미구현)를 표시해서, 이 문서만 보고 다음에 뭘 만들어야 하는지 알 수 있게 한다.

### 노션 문서와의 역할 분담

내용이 겹치면 반드시 한쪽이 낡는다. 이렇게 나눈다.

| | 담는 것 |
|---|---|
| **이 문서** | 데모 진행 흐름, 스테이지별 구현 현황, 설계 결정과 그 이유. 코드와 함께 버전 관리된다 |
| **노션 「퀘스트 작성 가이드」** | 퀘스트를 새로 만들 때의 작업 절차, 필드별 의미, 함정, 검증 방법 |
| **노션 「퀘스트 DB」** | 퀘스트별 실제 기입값 (Steps, Target ID, 대화 노드 등) |

**"어떤 필드에 뭘 넣는가"는 이 문서에 쓰지 않는다.** 노션을 가리킨다.

## 데모 범위

**데모 종료 지점: 스미스 퀘스트 체인 완결 (`Q_Smith_003` 완료 + 엔딩 재등장)**

데모 한 판으로 보여주려는 것:
1. 세계관 — 여기(주점)와 저기(현실)의 대비, 시공간 이동 능력
2. 핵심 루프 — 의뢰 수주 → 시공간 이동 → 수거/촬영 → 귀가 → 전달 → 보상
3. NPC 서사 — 스미스 한 명의 이야기가 시작부터 끝까지 닫힘

### 퀘스트 ID 네이밍
**코드(`DT_QuestData`) 기준인 `Q_Smith_001` 형식으로 통일한다.**
노션 「퀘스트 흐름 개요」의 `Q_S_SMT_001` 표기는 이 문서 기준으로 맞춰 갱신할 것.

---

## 진행 단계표

| StoryProgress | 위치/씬 | 사건 | 플레이어 행동 | 다음 단계 트리거 | 구현 상태 |
|---|---|---|---|---|---|
| 0 | 현실 · 들판 (`L_Field_01`) | 오프닝. 들판에 핀 꽃을 발견 | 꽃을 화분에 옮겨 담는다 | 화분 들고 주점으로 이동 | 구현됨 |
| 1 | 주점 (`L_TavernMain`) | 귀가. 주점에 화분을 놓는다 | 테이블에 화분 배치 | 배치 완료 → 나레이션 재생 | 구현됨 |
| 2 | 주점 (`L_TavernMain`) | 나레이션 종료 후 **하루 경과**. 스미스 첫 방문 | 맥주 접객 → 의뢰 수주 | 대화 완료 → `Q_Smith_001` 수락 | 구현됨 |
| 3 | 현실 · 주택가 (`L_Residential_01`) | 평범한 건물 촬영. **맹견이 잘못된 길을 막는다** | 주택가 풍경 촬영, 맹견은 따돌린다 | 사진 확보 후 귀가 | 구현됨 |
| 4 | 주점 (`L_TavernMain`) | 사진 전달. 스미스가 "영감이 안 온다"며 보수 지불 | 스미스와 대화 | `Q_Smith_001` 완료 | 구현됨 |
| 5 | 주점 (`L_TavernMain`) | 스미스 재방문. 독특한 건물 의뢰 | 대화 | `Q_Smith_002` 수락 | 구현됨 |
| 6 | 현실 · 랜드마크 3종 | 독특한 건물 촬영 | 미술관/전통건축/스카이스파이어 촬영 | **3장을 다 전달** → 스미스가 스카이스파이어를 택함 | 구현됨 |
| 7 | 현실 · 스카이스파이어 (`L_Landmark_SkySpire_01`) | 추가 의뢰 — 입체 모형 수거 | 내부 전망대에서 모형 획득 | 모형 들고 귀가 | 구현됨 |
| 8 | 주점 (`L_TavernMain`) | 모형 전달. 스미스 보수 지불 후 한동안 이탈 | 스미스와 대화 | `Q_Smith_003` 완료 | 구현됨 |
| 9 | 중앙 도시 (`L_CitySquare`) | **엔딩** — 스미스가 완성된 홀로그램 설계도를 보여주며 감사 인사 | 관람 | 데모 종료 화면 | 구현됨 |

---

## ⚠️ 선행 시스템 작업

콘텐츠 배치보다 **먼저** 끝내야 하는 것들. 나중에 하면 이미 만든 퀘스트/세이브를 다시 손봐야 한다.

> **진행 상황 (2026-07-26): A·B·C·D 코드 작업 완료.** 브랜치 `feat/item-instance-data`.
> **(2026-08-05): 에디터 작업 1~5 완료 — Stage 0~1이 한 줄기로 완주된다.** 브랜치 `feat/quest-content-04`.
> 남은 선행 작업은 **E(데모 엔딩 화면)** 뿐이고, 다음은 Stage 2(스미스 첫 방문) 콘텐츠다.

### A. 인벤토리 개체별 데이터 (per-instance data) — ✅ 완료

현재 구조는 **"같은 종류면 완전히 동일한 아이템"** 을 전제한다.

```cpp
// 현재 — 개체 고유 데이터를 담을 곳이 없다
class UGItemInstance {
    TObjectPtr<const UGItemDefinition> ItemDef;  // 설계도 포인터
    FInventoryItemHandle Handle;                 // 식별자
};

// 세이브도 ItemID 문자열 기반 — 같은 ID면 전부 같은 것으로 복원된다
struct FGuestSavedInventoryEntry {
    FName ItemID;
    FIntPoint TopLeft, Size;
    int32 Quantity;
};
```

사진은 한 장 한 장이 다르므로 이 전제를 깬다. `UGItemDefinition`의 `Fragments`(설계도 조립)에 대응하는 **런타임 짝**이 비어 있는 상태이며, 이는 사진만의 문제가 아니다 — 내구도, 각인, 수집 시각, 입수 경위 등 앞으로 필요한 모든 개체별 상태가 같은 빈칸을 쓴다.

- ✅ `FGItemInstanceData` — 개체별 데이터의 조상. `UGItemInstance`가 `FInstancedStruct`로 보유
- ✅ `SetInstanceData`는 계보를 검사해 거부하고, `GetInstanceData<T>`는 `static_assert`로 잘못된 타입을 컴파일 단계에서 차단
- ✅ `GrantItemWithData` / `PlaceItemAt` 경로 추가 (기존 `GrantItem`은 위임만 하므로 호출부 불변)
- ✅ `FGuestSavedInventoryEntry::InstanceData` 세이브 왕복
- ✅ 구버전 세이브는 빈 값으로 로드되어 그대로 동작 — 마이그레이션 불필요

### B. 사진의 아이템화 — ✅ 완료

**목표: 촬영하면 사진이 인벤토리 아이템으로 들어가고, 디지캠 「찍은 사진」 메뉴에서도 확인된다.**

현재는 사진과 아이템이 완전히 분리된 두 세계다.

| | 현재 사진 | 현재 아이템 |
|---|---|---|
| 저장소 | `GPhotoLibrarySubsystem`의 `TArray<FPhotoData>` | `GInventoryComponent` 그리드 |
| 정체 | 구조체(값) | `UGItemInstance`(오브젝트) |
| 세이브 | `SavedPhotos` 별도 배열 | `SavedInventory` |
| UI | 디지캠 갤러리 탭 | 인벤토리 그리드 |

- ✅ `FGPhotoItemInstanceData` — 사진 개체 데이터
- ✅ 촬영 시 인벤토리에 사진 아이템 지급. 공간이 없으면 픽셀 읽기·PNG 압축 **전에** 취소하고 `TakePhoto`가 `false` 반환 (디지캠 이동 자체는 막지 않음)
- ✅ `GPhotoLibrarySubsystem`을 자체 배열에서 **인벤토리 조회 뷰**로 전환
- ✅ `SavedPhotos` 별도 배열 제거 (인벤토리 세이브로 일원화)
- ✅ `RestorePhotoSnapshots` — 세이브 로드 시 PNG에서 텍스처 복원. 레벨 전환처럼 텍스처가 살아 있으면 재디코딩을 건너뛴다
- ✅ 인벤토리 복원과 사진 복원을 `GuestGameInstance::RestoreInventory`로 묶음 (호출부 3곳 중복 제거)
- ✅ **(에디터)** `DA_Item_Photo` 생성 + 카메라 컴포넌트에 지정 — 「에디터에서 해야 할 일 · 1」에서 실측 확인 완료

`FPhotoData`에는 이미 촬영 장소·시간이 들어 있다 — `InGameYear` / `AreaCode` / `PlaceName` / `StoryDate` / 촬영 시각. 별도 추가 불필요.

> **DSLR 기능은 최종적으로 전부 들어간다** — 노출 보정, 조리개·셔터·ISO, 초점(피사계심도), 뷰파인더 등.
> 다만 데모에서는 조작 UI를 만들지 않고, **구조만 미리 열어둔다.**
>
> 구체적으로 이 작업(B)에서 지켜야 할 것:
> - 사진 개체 데이터는 **촬영 설정(FCameraSettings 같은 것)을 나중에 필드로 붙일 수 있는 형태**로 만든다.
>   지금은 비어 있어도 되지만, 나중에 필드를 추가할 때 세이브 마이그레이션이 필요 없어야 한다.
> - 촬영 경로(`GCameraComponent` → 사진 생성)를 **한 군데로 모아둔다.**
>   나중에 노출·초점이 결과 이미지에 영향을 주려면 이 지점 하나만 고치면 되도록.
>
> 이렇게 해두면 DSLR 기능 추가가 "기존 구조에 파라미터를 얹는 일"이 되고, 인벤토리·세이브를 다시 건드릴 필요가 없다.

### C. Photo 퀘스트 목표 타입 — ✅ 완료

- ✅ `EQuestObjectiveType::Photo` 추가
- ✅ `FPhotoData::SubjectID` — 무엇을 찍었는가. 퀘스트 목표의 `TargetID`와 대조
- ✅ `FSpacetimeData::PhotoSubjectID` — 그 좌표에서 찍은 사진에 기록될 촬영 대상 식별자
- ✅ 촬영 시 `SubjectID`가 지정돼 있으면 `OnObjectiveUpdated` 브로드캐스트

**판정 방식 (확정):** **장소 단위**로 동작한다 — 한 좌표 = 한 피사체.
사진의 `SubjectID`는 **촬영 당시 플레이어가 있던 좌표**의 `PhotoSubjectID`에서 온다.

`SubjectID`라는 한 겹을 둔 덕분에, 추후 카메라에 트레이스가 생기면 **그 필드를 실제 피사체로 채우기만 하면 되고** `DT_QuestData`의 목표 데이터와 판정 로직은 그대로 둘 수 있다.

> 따라서 아파트/주택가/달동네는 현재 구조에서 **각각 다른 좌표(`DT_SpacetimeData` 행)** 로 두어야 구분된다.
> 피사체 조준(트레이스)이 생기면 한 레벨 안에 세 피사체를 두는 방식으로 바꿀 수 있다.

### C-2. 촬영과 이동의 분리 — ✅ 완료

**바뀐 것**: 원래 디지캠 셔터 하나가 "이동 직전 자동 촬영 + 시공간 이동"을 겸했다.
그래서 **찍히는 그림은 출발지인데 사진에 박히는 정보는 목적지**였다 —
들판에서 주택가 좌표를 입력하고 셔터를 누르면 들판 사진에 "주택가 · `Photo_House`"가 붙어,
스미스의 주택가 사진 의뢰가 들판 사진으로 완료됐다.

- ✅ 이동에 딸린 자동 촬영 제거
- ✅ `UGDigicamComponent::HandleShutter()` — **촬영 전담**. 지금 있는 곳을 찍는다
- ✅ `UGDigicamComponent::HandleTravel()` — **이동 전담**. 좌표가 맞춰졌을 때만 동작
- ✅ `IA_DigicamTravel` — 이동 확정용 별도 입력. 되돌릴 수 없는 행동이라 셔터와 키를 나눴다
- ✅ `UGSpacetimeSubsystem::GetCurrentLocation()` — **현재 좌표**. 사진의 장소·연도·`SubjectID`의 단일 출처
  - `DoTravel()`에서 도착지를 확정
  - `PostLoadMapWithWorld`에서 레벨 이름으로 역조회 (문 이동·세이브 로드처럼 `ExecuteTravel`을 거치지 않은 경로)
  - `EnsureCurrentLocation()` — 좌표가 비어 있으면 촬영 시점에 다시 확정한다
  - 세이브 연동 (`SavedLocationYear` / `SavedLocationAreaCode` — 좌표가 아니라 좌표를 찾는 열쇠만 저장)

> ⚠️ **`PostLoadMapWithWorld`는 PIE 시작 레벨에 대해 오지 않는다.** 실측으로 확인했다 —
> 맵이 GameInstance보다 먼저 준비되는 경로라 첫 레벨만 훅을 놓친다.
> 그래서 `EnsureCurrentLocation()`이 없으면 **시작 레벨에서 찍은 사진에만 장소가 비었다.**
> 앞으로 현재 좌표를 읽는 코드를 새로 쓸 때는 델리게이트가 이미 돌았다고 가정하지 말 것.

> ⚠️ 촬영이 필요한 레벨은 **반드시 `DT_SpacetimeData`에 행이 있어야 한다.**
> 행이 없으면 그 레벨의 사진에는 장소 정보가 비어 들어가고 로그에 경고가 남는다.

**남은 이름 빚**: `FOnShutterDenied` 델리게이트는 실제로는 *이동* 거부 시에만 발생한다.
셔터가 이동을 겸하던 시절의 이름인데, 기존 BP 바인딩을 깨지 않으려 그대로 뒀다.

### C-3. 뷰파인더 비용 — ✅ 완료

`SetupCapture()`가 BeginPlay에서 `bCaptureEveryFrame = true`로 켠 뒤 한 번도 끄지 않았다.
디지캠을 꺼내지 않은 평상시에도 **씬 전체가 매 프레임 두 번 렌더링**되고 있었다.

- ✅ `SetupCapture()` 기본값을 `false`로
- ✅ `UGCameraComponent::SetViewfinderActive(bool)` 추가 — 켜는 순간 한 장 그려 첫 프레임 빈 화면 방지
- ✅ `ActivateDigicam()` / `DeactivateDigicam()`에서 켜고 끈다

> 디지캠을 **닫을 때는 `OnTabDeactivated`가 오지 않는다** (`SwitchTab`에서 탭 전환 시에만 호출).
> 그래서 끄는 책임은 `DeactivateDigicam()`에 둬야 한다.
>
> 더 좁히고 싶다면 `WBP_DigiTab_Camera`에서 `OnTabActivated` / `OnTabDeactivated`에
> `SetViewfinderActive`를 물려 **Camera 탭을 보고 있을 때만** 돌게 할 수 있다 (선택).
> 그 경우에도 위의 `DeactivateDigicam()` 처리는 남겨둘 것.

### D. 날짜 시스템 — ✅ 완료

- ✅ `GSpacetimeSubsystem::CurrentDay` (1일차부터)
- ✅ 자정 경과 시 자동 진행. 히치로 하루를 여러 번 넘겨도 넘긴 만큼 정확히 센다
- ✅ `AdvanceDay(NumDays, NewHour)` — 시각을 함께 지정할 수 있어 "다음 날 아침 9시"를 한 번에 표현
- ✅ `OnDayChanged` 델리게이트
- ✅ 세이브 연동 (`SavedWorldDay`, 구버전은 -1 센티널로 1일차 유지)

**날짜 진행 트리거 (확정):** 자정 경과(자동) + 나레이션 종료(데이터 지정).
`UGNarrationDataAsset::DaysToAdvanceOnFinish` / `HourOnFinish`를 채우면 나레이션이 끝날 때 날짜가 넘어간다.
화면이 페이드아웃되는 동안 적용되므로, 나레이션이 걷히면 이미 다음 날이다.

### 진행도도 나레이션이 올린다 — `StoryProgressOnFinish`

스토리 진행도를 올리는 곳은 **둘**이고, 어느 쪽을 쓰느냐가 곧 시점을 정한다.

| 올리는 곳 | 시점 |
|---|---|
| `FQuestData::StoryProgressOnComplete` | 퀘스트가 완료되는 즉시 |
| `UGNarrationDataAsset::StoryProgressOnFinish` | 나레이션이 끝나고 화면이 걷힐 때 |

처음에는 퀘스트 쪽만 있었는데, 그러면 **연출 도중에 세계가 바뀐다.** `CompleteQuest`가
진행도를 올리면 그 안에서 곧바로 `OnQuestListChanged`가 브로드캐스트되고, 그것을 구독하는
NPC가 가시성을 재평가한다. 나레이션 요청은 그보다 뒤라서, **스미스가 나레이션과 동시에
나타나버렸다** — 하룻밤이 지나고 찾아와야 할 손님이 하루가 지나기도 전에 앉아 있었다.

그래서 진행도 상승을 나레이션 종료 시점으로 옮겼다. 날짜도 진행도도 같은 자리에서 바뀌므로
**세계가 바뀌는 시점이 한 곳으로 모인다.**

→ Stage 1의 "꽃 배치 → 나레이션 → 하루 뒤 스미스"가 **코드 수정 없이 데이터만으로** 완성된다.
`Q_Field_002`는 진행도를 올리지 않고, `DA_Narration_Tavern_001`이 `StoryProgressOnFinish = 2`로 올린다.

> 나레이션이 붙은 퀘스트에서 **둘을 동시에 쓰지 않는다.** 둘 다 채우면 진행도가 두 번 올라
> 게이팅이 엉뚱하게 풀린다.

### E. 데모 엔딩 화면

- ✅ 데모 종료 화면 — `WBP_DemoEnd` / `GuestDemoEndWidget`, 나레이션 시스템 재사용으로 구현 완료

> **범위 (2026-08-26 확정): "데모가 여기서 끝났다" 정도로 간단하게.** 제작진 크레딧은 넣지 않는다.
- 나레이션 시스템(`UGNarrationDataAsset` + `WBP_Narration`)을 그대로 재사용하면 신규 위젯 없이 처리 가능

---

## 상세 — Stage 0: 오프닝 (현실 · 들판)

- **씬**: 현실 세계의 들판. 주인공이 핀 꽃 한 송이를 화분에 옮겨 심는다.
- **레벨**: `L_Field_01` (`Content/Maps/Earth/Field/L_Field_01.umap`)
- **의도**: 튜토리얼 겸 세계관 제시 — 시간과 공간을 이동할 수 있다는 것을 첫 이동으로 보여준다.
- **플레이어 행동**: 퀘스트 UI가 뜨고, 들판을 돌아다니다 특정 꽃과 상호작용 → 화분에 담긴 꽃이 인벤토리에 들어옴 → 트래커가 다음 단계(귀가)로 넘어감
- **다음 단계 트리거**: 화분 들고 주점으로 이동 → 씬 전환
  - 이동 수단: 디지캠(`UGDigicamComponent`) → `GSpacetimeSubsystem::ExecuteTravel` → `OpenLevel`
- **구현 현황**:
  - ✅ `AGItemPickup` — 꽃 줍기·인벤토리 획득·퀘스트 목표 갱신
  - ✅ `AGQuestAutoStarter` — 레벨 진입 시 NPC 없이 퀘스트 자동 수락
  - ✅ `DA_Item_Flower` (`Content/Items/Definitions/Quest/`)
  - ✅ `DT_QuestData`의 `Q_Field_001` '분위기 전환' (Step01: Collect(Flower))
  - ✅ `L_Field_01`에 `AGItemPickup`(꽃) + `AGQuestAutoStarter` 배치
  - ✅ **(에디터)** `Q_Field_001`을 꽃 줍기까지로 축소 + `StoryProgressOnComplete = 1` (아래 「퀘스트 분할」)
- **구현 상태**: 구현됨 — 실측 확인 완료 (꽃 줍기 → 진행도 1 → `Q_Field_002` 자동 수락)

### 퀘스트 분할 — 주점 이동 게이팅 (확정)

**문제**: `Tavern` 좌표의 `RequiredStoryProgress`가 `0`이라 **꽃을 줍지 않고도 주점에 갈 수 있다.**
퀘스트 흐름상 주점 이동 조건은 "꽃을 인벤토리에 넣는 것"인데 그게 강제되지 않는다.

**구조적 제약**: `StoryProgressOnComplete`는 **퀘스트 단위** 필드다(`FQuestData`). 단계 단위가 아니다.
그런데 원래 설계는 꽃 줍기와 주점 도착·배치가 **같은 퀘스트의 다른 단계**였다.
그러면 진행도가 오르는 시점이 주점에서 화분을 놓은 *뒤*라서, 주점 이동을 막는 데 쓸 수 없다.

**채택안 — 퀘스트를 둘로 쪼갠다** (데이터만으로 해결). ✅ 적용 완료:

| 퀘스트 | 범위 | 핵심 필드 |
|---|---|---|
| `Q_Field_001` '분위기 전환' | 꽃 줍기까지 | `StoryProgressOnComplete = 1`, `NextQuestID = Q_Field_002` |
| `Q_Field_002` '꽃의 자리' | 귀가(Step02) + 화분 배치(Step03) | `RequiredStoryProgress = 1`, `NarrationOnComplete = DA_Narration_Tavern_001` |

그리고 `DT_SpacetimeData`의 `Tavern` 행에 **`RequiredStoryProgress = 1`**. ✅
→ 꽃을 줍기 전에는 주점 좌표가 `Locked`으로 뜨고 이동이 거부된다.

> ⚠️ **미검증**: "꽃을 줍지 않고 주점 이동을 시도하면 거부된다"는 경로는 아직 실제로 밟아보지 않았다.
> 데이터는 넣었으나 거부 동작 자체는 확인 필요.

**주의 — `NextQuestID`는 비어 있어도 경고가 없다.** `GQuestSubsystem.cpp:194`가
`if (!NextQuestID.IsNone())`로 조용히 건너뛰므로, 연결이 안 되면 로그에 아무것도 남지 않는다.
"퀘스트 완료" 다음 줄에 "연결 퀘스트 … 자동 수락"이 없으면 이 필드를 의심할 것.

**기각안**: `FQuestStepData`에 단계 단위 `StoryProgressOnComplete`를 추가하는 방법.
퀘스트를 하나로 유지할 수 있지만 개념이 하나 늘어난다. 스미스 체인도 퀘스트 단위로 끊기므로
퀘스트 분할 쪽이 일관된다. 다만 단계 단위 진행도 자체는 나중에 쓸 데가 있어 TODO에 남긴다.

## 상세 — Stage 1: 귀가 (주점 Guest)

> ⚠️ **정정**: 이전 판에서 이 단계를 "현실세계 · 집"으로 적었으나 틀렸다.
> 여기서 말하는 "집"은 **이세계 주점 `L_TavernMain`** 이다. 라무스에게 주점이 곧 집이다.

- **씬**: 디지캠으로 주점 좌표로 이동 → 도착 시 "귀가" 목표 자동 완료 → 테이블에 화분을 올려두면 Step 완료
- **레벨**: `L_TavernMain` (`Content/Maps/Beyond/Tavern/L_TavernMain.umap`) — 노션 레벨 DB상 "에셋 배치" 30%
- **플레이어 행동**: 주점 도착 → 테이블(`AGItemPlacementPoint`)과 상호작용 → 인벤토리의 화분이 제거되고 테이블 위에 시각적으로 배치됨
- **다음 단계 트리거**: 배치 완료 → **나레이션 재생** → 하루 경과 → 스미스 등장
- **구현 현황**:
  - ✅ `AGQuestReachTrigger` — Reach 목표 자동 완료
  - ✅ `AGItemPlacementPoint` — 인벤토리에서 제거 후 월드에 시각화 + Place 목표 브로드캐스트
  - ✅ `EQuestObjectiveType::Place`
  - ✅ 나레이션 시스템 (`UGNarrationDataAsset`, `WBP_Narration`, `GQuestSubsystem::OnNarrationRequested`)
  - ✅ (에디터) `DT_QuestData`에 **`Q_Field_002`** 신설 (Step02 Reach → Step03 Place) — 「퀘스트 분할」 참고
  - ✅ (에디터) `L_TavernMain`에 `AGQuestReachTrigger`(`Reach_Home`) + `AGItemPlacementPoint`(RequiredItem=DA_Item_Flower) 배치
  - ✅ (에디터) `DT_SpacetimeData`의 `Tavern` 행 (2026 / 0)
  - ✅ (에디터) `Tavern` 행의 `RequiredStoryProgress`를 `1`로 — 꽃을 줍기 전에는 주점에 못 가게
  - ✅ (에디터) 나레이션 애셋 본문 작성 — `DA_Narration_Tavern_001` 세 장으로 채움 (2026-09-03)
  - ✅ 날짜 시스템(선행작업 D) 연동 — `DaysToAdvanceOnFinish = 1`, `HourOnFinish = 9.0`
- **구현 상태**: 구현됨 — 실측 확인 완료
  (도착 → Step02 완료 → Step03 → 화분 배치 → `Q_Field_002` 완료 → 나레이션 → `1일 경과 → 2일차 9.00시`)

## 상세 — Stage 2~4: 스미스 첫 방문 (`Q_Smith_001` 평범한 것들의 기록)

- **씬**: 주점. 스미스가 첫 손님으로 들어온다.
- **대화 흐름** (노션 「스미스」 문서 기준):
  1. 호기롭게 들어와 맥주 한 잔 주문 → 원샷 (호탕한 성격 제시)
  2. 두 번째 맥주를 주문하며 자신이 건축가임을 밝힘
  3. 주인공이 주점을 물려받았다는 것을 언급, 마음에 드는 건물이 없었다고 한탄
  4. 현실 세계의 건물들을 보면 영감이 떠오를지도 모르겠다며 의뢰
- **수거 대상**: **주택가 사진 1장** (`Photo_House`). 좌표는 `DT_SpacetimeData`의 `Residential_2010` 행 → `L_Residential_01`, 2010/7
- **결말**: 스미스는 "이미 비슷한 걸 지어봤다"며 영감을 못 얻지만, 다음엔 독특한 것을 달라고 하며 **보수 지불**

> **사진 3종 → 1장 축소 (확정).** 판정이 장소 단위(한 좌표 = 한 피사체)라 3종을 구분하려면
> 좌표 세 개가 필요한데, 셋이 같은 레벨을 가리키면 플레이어는 같은 풍경을 세 번 찍게 되고
> 레벨을 셋으로 나누면 작업량이 3배가 된다. 데모의 핵심 루프 시연에는 1장으로 충분하다.
> 늘릴 때는 `DT_SpacetimeData`에 좌표 행을 더하고 Step01에 목표만 추가하면 된다.

### 맹견 — 잘못된 길을 막는 장애물 (2026-08-26 확정)

> **현황 (2026-10-23).** AI는 PR #64·#81·#102·#105·#111로 완성돼 있고(시야 감지, 추격, 공격, Patrol),
> 죽었을 때의 처리(주점 복귀)는 PR #118로 들어갔다.
> **배치와 NavMesh도 끝났다** — `L_Residential_01`에 `NavMeshBounds_Village`(마을 전체, 12000×10000×4400)와
> `BP_GuardDog_BrA`(샛길 BrA 막다른 발판, X2100 Y-3200, +Y를 바라봄)를 두고 내비게이션을 빌드해 저장했다.
> `BP_GuardDogController`의 `SightDataAsset`이 비어 있어 생성자 기본값(시야 1500 / 상실 1800)을 쓰고 있었는데
> `DA_GuardDog_Sight`(900/1400/55°)를 연결했다. PIE 기동 시 `LogCrowdFollowing: Unable to find RecastNavMesh`
> 경고 한 줄이 뜨는데, CrowdManager가 NavData 등록보다 먼저 만들어져서 나는 순서 경고라 동작과 무관하다.

주택가에는 맹견이 있다. **성격은 전투가 아니라 길막이다.**

- **촬영을 막지 않는다.** 가면 안 되는 길(샛길·지름길 입구)을 지킨다
- **죽일 필요 없다.** 싸우는 게 아니라 피하고 **따돌리는** 것
- **`Q_Smith_001` 완료 조건과 무관하다.** 사진만 찍어 오면 퀘스트는 닫힌다

그래서 시야 수치(`DA_GuardDog_Sight`)의 기준은 "얼마나 무서운가"가 아니라
**"도망치면 실제로 떨어지는가"** 다. 모퉁이를 돈 뒤에도 계속 붙어 있으면
장애물이 아니라 벌이 된다.

AI 자체는 구현이 끝나 있다(PR #64·#81·#102·#105·#111). 배치와 NavMesh는 2026-10-23에 넣었다 —
샛길 BrA는 메인 골목에서 갈라져 올라가는 막다른 길이라 "가면 안 되는 길" 조건에 맞고,
발판(BrA_Pad_02)에서 메인 골목까지가 1500~1650cm라 시야 900/상실 1400 기준으로는
**샛길에 들어와야만 반응**하고 메인 골목으로 되돌아가면 떨어진다. 체감 튜닝은 PIE로 밟아보고 `DA_GuardDog_Sight`에서.

### 죽으면 어떻게 되는가 (2026-08-26 확정)

**주점으로 돌아간다.**

일반 아이템은 잃고 **퀘스트 아이템은 잃지 않는다**는 것이 원칙이다.
다만 주택가에서 잃을 일반 아이템이 없고 사진은 퀘스트 아이템이므로,
**데모에서는 아이템 손실 처리를 만들지 않는다.**

> 현재 `AGuestCharacter::HandleDeath()`는 이동·입력만 끊고 끝난다.
> 플레이어 쪽 피격 경로(체력 감소)도 비어 있어, 맹견을 배치하려면 이 둘이 먼저 필요하다.

### 퀘스트 구조

수락은 **대화**가, 완료는 **Talk 목표**가 맡는다.

```
Q_Smith_001  '평범한 것들의 기록'   (RequiredStoryProgress = 2)
├ Step01  Photo  Photo_House    "주택가의 평범한 풍경을 찍어오자"
└ Step02  Talk   Smith_Deliver  "스미스에게 사진을 보여주자"

수락: DT_Smith의 Smith_Order_05 노드에 QuestEventID = Q_Smith_001
```

**`TalkObjectiveID`가 NPC당 하나뿐**이기 때문이다. 스미스는 「의뢰 수주」와 「사진 전달」 두 번
대화하는데 Talk 목표 ID는 하나만 가질 수 있어서, 수락을 Talk 목표로 두면 전달에 쓸 것이 없다.

목표 갱신이 현재 단계만 훑으므로, 대화가 끝날 때마다 `Smith_Deliver`가 브로드캐스트돼도
Step01(Photo) 중에는 무시된다. 그래서 이 구조가 안전하다.

**선택지 조건**(`FDialogueChoice::ConditionID`)은 이때 구현했다. 필드만 있고 아무도 읽지 않아
선택지가 늘 전부 보였다 — 첫 만남부터 "(사진을 보여준다)"가 떠 있었다. 이제 `Q_Smith_001`은
"그 퀘스트 진행 중", `Q_Smith_001.Step02`는 "진행 중이고 현재 단계가 Step02"로 해석된다.
단계까지 볼 수 있어야 "사진을 찍어온 뒤에만" 같은 조건이 표현된다. 사용법은 노션 가이드 참고.

- **구현 현황**:
  - ✅ NPC 등장 게이팅 — `RequiredStoryProgress` / `ApplyStoryProgressVisibility()`
  - ✅ 바 대화 시스템 — `ABarCustomerNPC`, `WBP_BarDialogue`
  - ✅ 선행작업 A·B·C (사진 아이템화 + Photo 목표)
  - ✅ (에디터) `DT_QuestData`의 `Q_Smith_001` 행
  - ✅ (에디터) 스미스 대화 노드 (`DT_Smith` 9행 + `DA_Smith_Dialogue` 연결)
  - ✅ (에디터) `BP_Smith` 등장 설정 및 `L_TavernMain` 배치
  - ✅ 판정 기준 확정 — 장소 단위 (선행작업 C)
  - ✅ (에디터) `L_Residential_01` 촬영 구역 제작 — 달동네 블록아웃 (PR #103)
- **구현 상태**: 부분구현 — 퀘스트·대화 흐름과 촬영지 블록아웃 완성. 피사체 지정만 남음

## 상세 — Stage 5~6: 스미스 재방문 (`Q_Smith_002` 독특한 건물 탐색)

- **활성화 조건**: `Q_Smith_001` 완료 후 일정 경과 (노션 기준). 데모에서는 `StoryProgress` 게이팅으로 처리
- **대화**: 다시 맥주 두 잔. 삶이 무료해지고 있으며 정말 놀라운 것을 만들어 보고 싶다고 토로
- **수거 대상**: 독특한 건물 사진 — 후보로 기존 랜드마크 맵 활용
  - `L_Landmark_Museum_01` (미술관)
  - `L_Landmark_Traditional_01`
  - `L_Landmark_SkySpire_01`
- **결말**: 스미스가 그중 **스카이스파이어**를 선택 → "좀 더 입체적으로 보고 싶다"며 추가 의뢰

> **전달 방식 (2026-08-26 확정): 플레이어가 고르지 않는다.**
> 사진 3장을 **다 주고**, 스미스가 그중에서 스스로 택한다.
> 따라서 선택지를 런타임 인벤토리 내용으로 채우는 **대화 분기는 필요 없다.**
> 퀘스트 목표는 "3장을 다 확보했는가"로 잡고, 스미스가 스카이스파이어를 골랐다고
> 말하는 것은 평범한 대화 노드 하나로 처리한다.
- **구현 현황**:
  - ✅ `Q_Smith_002` 퀘스트·대화 구현 (2026-09-02) — 인게임 완주 확인
  - ✅ (에디터) 랜드마크 3개 맵 블록아웃 — SkySpire(PR #104), Museum·Traditional(이번 작업)
  - ✅ (에디터) 랜드마크 3개 맵 촬영 대상 정비 — 「피사체 인식」절 참고, 2026-08-27 실측 확인 완료
  - ~~사진 여러 장 중 하나를 NPC가 고르는 대화 분기~~ ✅ 불필요로 확정 — 3장을 다 주고 스미스가 택한다
- **구현 상태**: 구현됨 (2026-09-02)

### 대화 선택지 조건 문법

`FDialogueChoice::ConditionID`에 쓴다.

| 문법 | 뜻 |
|---|---|
| `Q_Smith_001` | 진행 중 |
| `Q_Smith_001.Step02` | 진행 중 + 현재 단계 일치 |
| `Q_Smith_001.Completed` | 완료함 |
| `!조건` | 부정 |
| `조건A&조건B` | 둘 다 만족 |

수락 선택지는 조건 하나로 안 된다. "1번을 끝냈다"만 걸면 2번을 수락한 뒤에도 계속 뜨고,
`IsQuestActive`는 완료된 퀘스트에도 `false`를 주므로 부정 하나로도 안 된다. 그래서
`Q_Smith_001.Completed&!Q_Smith_002&!Q_Smith_002.Completed`처럼 세 개를 잇는다.

### Talk 목표는 대화 노드가 발화한다

`FDialogueNode::TalkObjectiveID`에 넣는다. **NPC 속성에 두면 안 된다.**

같은 NPC라도 트리거로 다가가면 바 대화(`OpenBarDialogue`), `E`를 누르면 NPC 대화
(`OpenNPCDialogue`)로 열리는데, 목표를 NPC에 두면 **바 대화 경로에서만 발화한다.**
실제로 스미스 등 뒤에서 `E`로 말을 걸면 대화는 정상인데 퀘스트가 끝나지 않았다.
노드가 들면 공통 부모(`UGuestDialogueWidgetBase`)가 처리하므로 어느 경로든 같다.

## 상세 — Stage 7~8: 모형 수거 (`Q_Smith_003` 전망대 모형 수거)

- **씬**: 스카이스파이어 내부 전망대
- **레벨**: `L_Landmark_SkySpire_01` — 노션 레벨 DB "현실 세계 — 스카이스파이어 내부" (미시작). **`ITEM_SKY_001` 배치 필요**
- **플레이어 행동**: 전망대에서 스카이스파이어 모형 획득 → 귀가 → 스미스에게 전달
- **결말**: 스미스가 감사를 표하고 보수 지불 후 한동안 주점에 나타나지 않음
- **구현 현황**:
  - ✅ `AGItemPickup` (기존 시스템 재사용)
  - ✅ `DA_Item_SkySpireModel` (`ITEM_SKY_001`) — 2×2, `SM_SkySpireModel`
  - ✅ `L_Landmark_SkySpire_01` 모형 배치 — 전망대는 블록아웃(PR #104)에 이미 있었다
  - ✅ `Q_Smith_003` 퀘스트·대화 (2026-09-02) — 인게임 확인
- **구현 상태**: 구현됨 (2026-09-02)

### 모형 메시는 타워를 병합해 만들었다

`Sky/Tower` 12조각을 **0.002로 축소한 복제본으로 만들어 병합**했다(`SM_SkySpireModel`, 14×14×72cm).
실루엣이 실제 탑과 같아 스미스의 "위로 갈수록 조금씩 돌아가는군" 대사가 손에 든 물건과 맞는다.

> ⚠️ **병합할 때 `merge_physics_data`를 켜야 한다.** 끄고 병합하면 콜리전 형상이 0개인
> 메시가 나오고, 컴포넌트 설정이 멀쩡해도 트레이스가 그냥 통과해 상호작용이 안 된다.
>
> ⚠️ **메시 자체를 모형 크기로 만들어야 한다.** 액터 스케일로만 줄이면 버리거나 다시
> 스폰될 때 원본 크기(362m)로 나온다. `build_scale3d`는 파이썬에서 리빌드가 걸리지
> 않아 바운즈에 반영되지 않았다 — 축소 복제본을 만들어 병합하는 쪽이 확실하다.

### 전망대까지는 텔레포트로 간다

엘리베이터를 실제로 만들지 않기로 했다(2026-09-02 확정). 타워가 362m라 올라가는 연출을
만드는 비용이 데모 값어치에 비해 크다.

`AGTeleportPoint`를 새로 만들어 1층 문(`TP_Lobby`)과 전망대 문(`TP_Deck`)을 잇는다.
`AGDoorLevelTransition`은 레벨을 갈아끼우므로 한 레벨 안의 이동에는 쓸 수 없다.

### 뒤쪽 스테이지 확인은 DebugSkipToQuest로

```
DebugSkipToQuest Q_Smith_003
```

`RequiredQuestID`를 거슬러 올라가 선행 퀘스트를 전부 완료 처리한 뒤 목표를 수락한다.

> ⚠️ **`DebugSetStoryProgress`로 진행도만 올려서는 수락되지 않는다.**
> `AcceptQuest`는 선행 퀘스트가 **실제 완료 장부에 있는지**를 본다.

## 상세 — Stage 9: 엔딩 (중앙 도시)

- **씬**: 중앙 도시 광장. 스미스가 스카이스파이어를 닮은 건축물의 **홀로그램 설계도**를 보여주며 감사 인사
- **레벨**: `L_CitySquare` (`Content/Maps/Beyond/City/L_CitySquare.umap`) — 노션 레벨 DB "중앙 도시 광장" (미시작)
- **결말**: 데모 종료 화면
- **구현 현황**:
  - ✅ 선행작업 E (데모 엔딩 화면) — `WBP_DemoEnd` (2026-09-03)
  - ✅ `CitySquare_2030` 좌표 행 (2030 / 21, 진행도 5 이상)
  - ✅ 엔딩 나레이션 `DA_Narration_Ending` + `AGNarrationTrigger` 배치
  - ✅ (에디터) 스미스 배치 — `SMITH_Stand` 자리, `RequiredStoryProgress = 5`
  - ✅ (에디터) `L_CitySquare` 블록아웃 — 원형 광장 + 8주 열주, 중앙 단상에 스카이스파이어를 닮은 홀로그램 자리
  - ✅ (에디터) 홀로그램 연출 1차 (2026-10-23) — `20_Dais/Holo_*` 8개(단 7개 + 첨탑)에 `VFX/Materials/M_Hologram`을 입혔다.
    Unlit·Translucent·양면. 프레넬 테두리 + 월드 Z 기준으로 흐르는 스캔라인이고, 파라미터(`HoloColor`, `ScanSpeed`, `ScanFrequency`, `ScanStrength`, `EdgeStrength`, `BaseGlow`, `BaseOpacity`)로 MI 없이 조절된다.
    더미 지오메트리(SM_Cube 적층)는 그대로다 — 스카이스파이어 실루엣 메시와 나이아가라 파티클은 아트 패스에서.
- **구현 상태**: 구현됨 (2026-09-03)

### 엔딩은 도착이 계기다

Stage 9에는 퀘스트가 없다. `Q_Smith_003`이 완료되면 진행도가 5가 되고 거기서 끝이며,
**중앙 도시에 도착한 것 자체가 엔딩의 조건**이다.

그래서 `AGNarrationTrigger`를 새로 만들었다 — 레벨에 도착하면 나레이션을 재생하는 액터다.
`RequiredStoryProgress`로 게이팅하므로 진행도가 모자라면 아무 일도 하지 않는다.

나레이션이 걷히면 데모 종료 화면으로 넘어간다. 이 전환은 `UGNarrationDataAsset`의
**`bShowDemoEndOnFinish`** 로 켠다 — 엔딩 나레이션에만 켜고 나머지는 지금처럼 그냥 닫힌다.

> **연도를 2030으로 둔 이유.** 스미스는 모형을 받고 "한동안은 못 올 것 같소,
> 지어야 할 게 생겼거든"이라고 말한다. 사진을 찍던 2026년 그대로면 그 사이가 없어진다.
> 설계도를 완성하고 실제로 짓는 데 걸린 시간이 좌표에 드러나야 한다.

> ✅ **한 번만 재생되게 고쳤다 (2026-09-03).** `GuestGameInstance::TryMarkPlayedOnce` —
> 배치 지점(`PlacedPointIDs`)과 같은 방식으로 `PlayedOnceIDs`에 기록해 중앙 도시에
> 다시 들어가도 재생되지 않는다. `AGNarrationTrigger::bPlayOnce`로 켠다.

---

## 에디터에서 해야 할 일

코드로는 만들 수 없어 에디터에서 직접 해야 하는 것들. **위쪽이 더 급하다.**

### 1. 사진 아이템 설계도 — ✅ 완료
- ✅ `DA_Item_Photo` (`Content/Items/Definitions/`) — `ItemID = Photo`,
  `UGItemFragmentInventory`(`GridSize = 2×2`, `ItemIcon` 비움 — 사진은 찍힌 장면이 아이콘이 된다)
- ✅ 플레이어 블루프린트의 **Camera 컴포넌트 → `Photo Item Definition`** 에 위 애셋 지정

> **촬영 파이프라인 실측 확인 완료** — 들판에서 SNAP → `사진 촬영 완료: 2026년 들판` → 인벤토리 진입(2×2).

### 1-2. 촬영/이동 분리에 따른 에디터 작업 — 이것도 없으면 이동이 안 된다
- ✅ **`IA_DigicamTravel`** 인풋 액션 애셋 생성 → IMC 바인딩 → `BP_GuestCharacter`에 지정
- ✅ `WBP_DigiTab_Collection`의 `HandleShutter` 호출 노드를 `HandleTravel`로 교체
- ✅ `WBP_DigiTab_Camera`의 `SNAP` 버튼을 `HandleShutter`에 연결 (`On Clicked` → Cast → Get Digicam Component → Handle Shutter)
- ✅ `DT_SpacetimeData`에 `Field_2026` 행 (`L_Field_01`, 2026/1, `RequiredStoryProgress = 999` — 한 번 떠나면 못 돌아감)

### 2. 촬영 대상 지정 (사진 퀘스트용)
- ✅ `Residential_2010` 행 (`L_Residential_01`, 2010/7, `PhotoSubjectID = Photo_House`)
- ✅ `Tavern` 행 (`L_TavernMain`, 2026/0, `PhotoSubjectID` 비움 — 의도된 것)
- ✅ `Museum_2026` (11) / `Traditional_2026` (12) / `SkySpire_2026` (13) — 2026년, `Photo_Museum` / `Photo_Traditional` / `Photo_SkySpire`

> **`AreaCode` 규칙 (2026-08-27 신설).** 원래 규칙이 없었다. 앞으로는 이렇게 쓴다.
>
> | 대역 | 뜻 | 현재 |
> |---|---|---|
> | `0` | 주점 (허브) | Tavern |
> | `1~9` | 레거시 개별 구역 | 들판 1, 주택가 7 |
> | `10번대` | 랜드마크 | 미술관 11, 전통건축 12, 스카이스파이어 13 |
> | `20번대` | 도시 | 중앙 도시 광장 21 |
>
> ⚠️ **기존 `AreaCode`를 다시 매기지 말 것.** 세이브가 `SavedLocationAreaCode`로 좌표를 역조회한다
> (연도 + 구역코드가 열쇠다). 번호를 바꾸면 기존 세이브가 좌표를 못 찾는다.

> 랜드마크 3행의 `RequiredStoryProgress`는 **`3`** 이다 (2026-09-02 정정).
>
> 처음에 진행 단계표의 「Stage 5」를 그대로 진행도 5로 옮겨 적었는데 **스테이지 번호와
> 진행도 값은 1:1이 아니다.** 실제 진행도는 `Q_Field_001` 완료 → 1, 나레이션 → 2,
> `Q_Smith_001` 완료 → 3으로 오른다. 5로 두면 첫 의뢰를 끝내도 랜드마크에 갈 수 없다.
> 진행도를 손댈 때는 표의 스테이지 번호가 아니라 `DT_QuestData`의 실제 값을 볼 것.
- ~~아파트/달동네 — 레벨을 나눌지 피사체 조준을 도입할지 미정~~
  → **데모에서는 주택가 1장으로 축소 (확정).** 근거는 「상세 — Stage 2~4」 참고.
  늘릴 때는 `DT_SpacetimeData`에 좌표 행을 더하고 Step01에 목표만 추가하면 된다

### 2-2. 피사체 컴포넌트 배치 (프레임 판정용) — 이게 없으면 예전대로 좌표 판정이다

코드는 완료됐다(「피사체 인식」 참고). 남은 건 배치뿐이다.

- ✅ `L_Residential_01` — `PhotoSubject_House` / `PhotoSubject_Apartment` 배치 완료
- ✅ `L_Landmark_Museum_01` — `PhotoSubject_Museum`
- ✅ `L_Landmark_Traditional_01` — `PhotoSubject_Traditional`
- ✅ `L_Landmark_SkySpire_01` — `PhotoSubject_SkySpire`

셋 다 `60_PhotoSubjects` 폴더에 두었고, 마커 위치가 박스 밖인지 좌표로 검산했다.
- ✅ `BP_GuestCharacter`의 카메라 컴포넌트 `SubjectResolution` = **`FrameOnly`** (2026-08-27)

> **전환 근거 — 촬영 대상 5개 전부 프레임 판정으로 실측 확인했다.**
>
> | 피사체 | 점유율 | 점수 |
> |---|---|---|
> | `Photo_House` | 75.4% | 0.2075 |
> | `Photo_Traditional` | 57.1% | 0.2210 |
> | `Photo_Museum` | 23.0% | 0.0706 |
> | `Photo_Apartment` | 21.2% | 0.0487 |
> | `Photo_SkySpire` | 7.4% | 0.0281 |
>
> ⚠️ **스카이스파이어 7.4%는 임계값(`MinScreenCoverage` 0.04)에 여유가 거의 없다.**
> 카메라 화각을 넓히면 점유율이 더 떨어져 판정이 죽는다. 화각을 건드릴 때 반드시 같이 볼 것.

**배치 방법.** Place Actors에서 **Actor**(Empty Actor가 아니다)를 놓고 Details의 **+ Add** →
`Photo Subject`. 그 다음:

- `SubjectID`를 `DT_QuestData`의 목표 `TargetID`와 맞춘다 (주택가는 `Photo_House`)
- `BoxExtent`로 대상을 감싼다. 블록아웃 건물은 `SM_Cube` 수십 개라 오너 바운즈로는 안 된다
- **컴포넌트의 상대 위치가 0인지 확인할 것.** 판정은 액터가 아니라 **컴포넌트 위치**를 쓴다.
  실제로 (3000, 0, 600) 어긋난 채로 배치돼 상자가 그만큼 밀려 있었다
- 임계값은 기본값(`MinScreenCoverage` 0.04 / `MinVisibleRatio` 0.25)으로 시작한다.
  촬영하면 로그에 `피사체 판정: <ID> (점유율 %, 점수, 후보 N)`이 찍히니 그걸 보고 맞춘다

**상자를 어디에 씌울지가 핵심이다.** 플레이어가 그 안을 걸어다니는 지역이면 그 안에서는
판정이 안 된다(위 1번). `L_Residential_01`은 마을 전체를 낮게 덮는 상자 하나로
「골목 하단에서 올려다보기」와 「정상에서 뒤돌아보기」 두 구도를 다 잡았다.
언덕 상단 군집만 따로 씌우려 했으나 근접면이 언덕에 파묻혀 어느 방향에서도 가려져 실패했다.

`L_Residential_01` 확정값:

| 피사체 | 중심 | 반크기 |
|---|---|---|
| `Photo_House` | `2400, 0, 690` | `4100, 4300, 710` |
| `Photo_Apartment` | `27045, -1000, 2530` | `3800, 14600, 2530` |

랜드마크 3종 확정값:

| 레벨 | 피사체 | 중심 | 반크기 | 씌운 대상 |
|---|---|---|---|---|
| Museum | `Photo_Museum` | `2862, -500, 1360` | `4038, 2500, 1160` | `20_Museum` 전체 |
| Traditional | `Photo_Traditional` | `243, 0, 1320` | `4058, 2550, 1120` | `30_Gate` + `40_Hall` |
| SkySpire | `Photo_SkySpire` | `14000, 0, 18700` | `3600, 3600, 17900` | `Sky/Tower`만 |

> **전통건축은 건물군 전체를 씌우면 안 된다.** 복합 전체 바운즈가 `X[-6900, 5540]`인데
> 마커 세 개(`PHOTO_Axis` -2660 / `PHOTO_Diagonal` -1460 / `PHOTO_OutsideGate` -5460)가
> **전부 그 안에 들어간다.** 그대로 씌우면 카메라가 박스 안이 되어 판정이 통째로 빠진다.
> 그래서 본체인 `40_Hall`(X는 78부터)만 씌웠고, 세 마커 모두 박스 서쪽 바깥에 남는다.
>
> **처음엔 `40_Hall`만 씌웠다가 판정이 아예 안 나와서 문까지 넓혔다.** 문이 본체를 가려
> 가시성이 임계값에 못 미쳤다. 문을 포함하니 점유율 57.1%로 통과했다.
>
> 대신 `PHOTO_Axis`(-2660)와 `PHOTO_Diagonal`(-1460)이 박스의 X·Y 안에 들어와,
> **높이(박스 바닥 Z=200)로만 박스를 벗어난다.** 3인칭 카메라가 그보다 높이 올라가면
> 그 두 지점은 판정이 죽는다. **문 밖(`PHOTO_OutsideGate`)이 확실한 자리다** —
> 여기는 X로 벗어나므로 카메라 높이와 무관하다.
> 마커 세 곳 중 한 곳만 통과하면 되는 것으로 확정했으므로 이대로 둔다.

> **스카이스파이어는 타워만 씌웠다.** `Sky/Podium`까지 넣으면 박스가 과하게 넓어지는데,
> 호수 건너 `PhotoSpot_Deck`(-18300)에서 보이는 실루엣은 타워가 전부다.

> **박스 바닥을 지면이 아니라 눈높이 위(Z=200)에서 시작했다.** 미술관은 바닥이 Z=0이라
> 박스를 지면까지 내리면 플레이어가 건물에 붙어 섰을 때 박스 안에 들어가 판정이 통째로 빠진다.
> 바닥을 올려두면 그 문제가 없고, 화면 점유율 손해는 미미하다. 다른 랜드마크도 같은 방식으로 간다.

랜드마크 3종은 각 맵의 오렌지 `PHOTO_*` 마커가 **사람이 서는 자리**이므로,
거기서 보이는 것에 박스를 씌우면 된다.

### 3. 시간 경과 연출 — ✅ 완료
- ✅ `DA_Narration_Tavern_001`의 **`Days To Advance On Finish`** = `1`
- ✅ **`Hour On Finish`** = `9.0` (다음 날 아침)

> **함정**: `Hour On Finish`에는 `EditCondition = "DaysToAdvanceOnFinish > 0"`이 걸려 있다
> (`GNarrationDataAsset.h:49`). `Days`를 1로 **확정하기 전에** `Hour`를 타이핑하면 값이 들어가지 않는다.
> 기본값 `-1.0`은 "시각은 건드리지 않음"이라, 이 경우 날짜만 넘어가고 시계는 흐르던 그대로다.
> 로그에 `→ 2일차 9.00시`가 아니라 어중간한 시각이 찍히면 이걸 의심할 것.

### 4. 퀘스트 분할 (주점 이동 게이팅 — 「Stage 0 · 퀘스트 분할」 참고) — ✅ 완료
- ✅ `DT_QuestData`의 `Q_Field_001`을 **꽃 줍기까지로 축소**
  - `StoryProgressOnComplete = 1`, `NextQuestID = Q_Field_002`, `NarrationOnComplete` 비움
- ✅ `DT_QuestData`에 **`Q_Field_002`** 신설 (Step02 Reach → Step03 Place)
  - `RequiredStoryProgress = 1`, `NarrationOnComplete = DA_Narration_Tavern_001`
- ✅ `DT_SpacetimeData`의 `Tavern` 행 → **`RequiredStoryProgress = 1`**

### 5. 나머지
- ⬜ `WBP_Narration`에 `Anim_ScreenFadeIn` / `Anim_ScreenFadeOut` (선택 — 없으면 컷 전환)
- ✅ `L_TavernMain`에 `AGQuestReachTrigger` + `AGItemPlacementPoint` 배치

> ⚠️ **기존 세이브의 사진은 유실된다.** `SavedPhotos` 배열을 제거하고 인벤토리로 일원화했기 때문이다.
> 개발 단계라 마이그레이션 코드는 넣지 않았다. 새로 시작하면 문제없다.

## 작업 순서 권고

1. ~~**선행 시스템** — A(개체별 데이터) → B(사진 아이템화) → C(Photo 목표) → D(날짜)~~ ✅ 코드 완료
2. ~~**에디터 작업 1~3** — 특히 `DA_Item_Photo`가 없으면 촬영 자체가 동작하지 않는다~~ ✅ 완료
3. ~~**Stage 1 마무리** — 주점 배치 + 나레이션까지 한 줄기로 플레이 가능하게~~ ✅ 완료
4. ~~**Stage 2~4** — 스미스 첫 방문~~ ✅ 완료
5. ~~**Stage 5~8** — 스미스 체인 나머지~~ ✅ 완료
6. ~~**Stage 9 + E** — 엔딩과 데모 종료 화면~~ ✅ 완료

**Stage 0~9 전 구간 코드·콘텐츠 완주 (2026-09-03 기준).** 남은 건 전부 에디터/아트 마감뿐이다 —
「에디터에서 해야 할 일」과 노션 데모 작업 보드 참고. 이 표는 더 갱신할 코드 순서가 없다.

## 데모 이후 예정
- **DSLR 촬영 기능 본편** — 노출 보정, 조리개·셔터스피드·ISO, 초점/피사계심도, 뷰파인더 UI
  (선행작업 B에서 구조를 열어두므로 인벤토리·세이브 재작업 없이 얹을 수 있어야 한다)
- **인화 모델 (사진 저장 구조 개편)** — 아래 참조
- 메인 퀘스트 체인 (노션상 미기획)
- 히든 퀘스트 (노션상 미기획)

### 인화 모델 — 사진 저장 구조 개편 (데모 이후)

**문제**: 시공간 이동 시 자동 촬영이라 이동할 때마다 사진이 인벤토리 칸을 먹는다.

**채택안**: 찍은 것은 전부 디지캠(갤러리)에 남고, 플레이어가 갤러리에서 골라 **"인화"** 했을 때
비로소 인벤토리 아이템이 된다. 분기를 *퀘스트 유무*가 아니라 **플레이어 선택**으로 옮기는 것.
서사적으로도 맞다 — 디지캠에 있는 건 데이터고, 남에게 건네려면 인화해야 한다.

**기각안**: "퀘스트가 있으면 인벤토리, 없으면 디지캠에 저장" — 채택하지 않는다.
- 촬영이 자동이라 플레이어가 통제할 수 없는 분기다. 퀘스트 수락 **전에** 찍은 사진은
  영영 퀘스트에 못 쓰고, 플레이어는 "찍었는데 왜 없어?"를 겪는다
- 저장소가 둘로 갈리면 세이브·복원·갤러리·스냅샷 텍스처 복원이 전부 두 갈래가 된다.
  `SavedPhotos`를 지우고 인벤토리로 일원화한 이유가 정확히 이것이었다
- 디지캠에만 있는 사진은 NPC에게 건넬 수단이 없다

**데모 범위에서는**: 저장소는 인벤토리 하나로 유지한다. 칸 압박은 `GridSize`를 작게 두고
필요 없는 사진을 버릴 수 있게 하는 선에서 해결한다.

**구현 시 주의**: 갤러리 저장소를 다시 만드는 작업이므로, 지금의
"저장소는 인벤토리 하나 / 갤러리(`UGPhotoLibrarySubsystem`)는 그걸 읽는 뷰" 구조가 바뀐다.
인화된 사진과 인화되지 않은 사진의 세이브 경로를 처음부터 하나로 설계할 것.

## TODO

### ✅ 완료 — Stage 1 완주 (2026-08-05)
꽃 줍기부터 화분 배치 후 하루 경과까지 실측 확인 완료. 아래 셋 모두 끝났다.

1. ~~`DA_Narration` 시간 경과 설정~~ → `DA_Narration_Tavern_001`, `Days = 1` / `Hour = 9.0`
2. ~~퀘스트 분할~~ → `Q_Field_001` 축소 + `Q_Field_002` 신설 + `Tavern` 행 게이팅
3. ~~`L_TavernMain` 배치~~ → 기존 배치분으로 충족 (`Reach_Home` 트리거 + 배치 지점)

### ✅ 완료 — Stage 2 스미스 첫 방문 (2026-08-07)

`Q_Smith_001` 행, `DT_Smith` 대화 노드 9행, `BP_Smith` 배치·설정까지 끝났다.
스미스에게 말을 걸어 의뢰를 받는 데까지 실측 확인 완료.

> **`Q_Field_002`의 `NextQuestID`는 비워둔다 (확정).** 예전 계획은 여기에 `Q_Smith_001`을
> 걸어 자동 수락시키는 것이었으나, **스미스 대화가 퀘스트를 수락**시키는 구조로 바꿨다.
> 하루가 지나면 스미스가 등장하고, `DialogueTrigger`에 플레이어가 들어가면 대화가
> 자동으로 시작되므로 별도 안내 없이 이어진다. 비어 있는 것이 정상이니 채우지 말 것.

### ✅ 완료 — 갤러리 썸네일 회색 (2026-08-10)

디지캠 갤러리 목록의 썸네일이 항상 회색으로만 보이던 문제. 원인은 코드가 아니라
`WBP_DigiTab_PhotoEntry`의 **`Border` → `Content Color and Opacity`가 `(0,0,0,0)`** 이었던 것.

이 값은 `Border` **자식 전부에 곱해진다.** 0이면 자식이 그리는 모든 색이 죽는다.
`IMG_Thumbnail`만 들여다봐서는 절대 안 나온다 — 브러시·틴트·가시성·크기 전부 정상으로
보이고, 실제로 정상이었다. 글자가 멀쩡했던 건 원래 검정이라 곱해도 티가 안 나서고,
상세 패널(`IMG_SelectedPhoto`) 사진이 정상이었던 건 그 `Border` 밖이라서다.

> **교훈: 자식 위젯이 "설정은 다 맞는데 안 보인다"면 부모의 `Content Color and Opacity`와
> `Is Enabled`를 먼저 볼 것.** 리플렉터의 자식 속성만 봐서는 원인이 드러나지 않는다.

### 다음 할 일

1. ~~**`L_Residential_01` 촬영 구역 제작**~~ ✅ 완료 (PR #103). 이어서 `L_Landmark_SkySpire_01`(PR #104),
   `L_Landmark_Museum_01` · `L_Landmark_Traditional_01` · `L_CitySquare` 블록아웃까지 완료.
   **데모에 필요한 레벨 블록아웃은 전부 끝났다.** 남은 건 마감과 배치 작업뿐이다 (아래 6번)
2. **피사체 인식 (프레임 기반)** ← **다음에 할 것.** 아래 「피사체 인식 설계」 참고.
   블록아웃이 끝나 한 레벨에 피사체가 여럿 생겼으므로 이제 이게 병목이다
3. **사진 비율·해상도 정리 (고도화 때)** — 촬영본이 `1920x1080`인데 썸네일 브러시는
   `300x180`이라 상세 패널에서 사진이 찌그러진다. 또 한 장이 약 8MB(BGRA)라
   장수가 쌓이면 메모리와 세이브 용량이 그대로 곱해진다. 촬영 해상도를 낮추거나
   썸네일용 축소본을 따로 만드는 쪽으로 정리할 것
4. **UI 텍스트 넘침 정리** — 전체화면에서 목표 문구·대사·버튼 라벨이 화면 밖으로 잘리던 것을
   코드에서 잡았다. `UGuestBlueprintLibrary::ApplyAutoWrap()`을 만들어 대사·응답 라벨·선택지·
   퀘스트 제목/설명/목표·나레이션 본문·사진 장소명 위젯의 `NativeOnInitialized`에서 호출한다.
   WBP 설정과 무관하게 자동 줄바꿈이 보장된다. 부모가 폭을 안 잡아주는 배치를 대비해 위젯마다
   `...WrapTextAt`(px, 기본 0 = 부모 폭 기준) 프로퍼티를 열어뒀다 — 실기 확인 후 필요한 곳만 채울 것.
   탭 버튼 라벨은 접으면 탭 크기가 흔들려 제외했다
5. ~~**패키징 테스트 환경**~~ ✅ 완료 (2026-09-05, PR #126·#127). 아래 「패키징」절 참고
6. **Stage 5~8** — 스미스 체인 나머지 (`Q_Smith_002`, `Q_Smith_003`)

### 레벨 블록아웃 현황

| 맵 | 상태 | 액터 | 촬영/관람 지점 마커 |
|---|---|---|---|
| `L_Field_01` | 완료 | — | — |
| `L_TavernMain` | 목조 3층으로 재구축 (2026-09-05, PR #123) | 402 | — |
| `L_Residential_01` | 블록아웃 완료 (PR #103) | 465 | — |
| `L_Landmark_SkySpire_01` | 블록아웃 완료 (PR #104) | — | — |
| `L_Landmark_Museum_01` | 블록아웃 완료 + 진입 동선 정리 (2026-09-05) | 108 | `PHOTO_AxisFrontal`, `PHOTO_Diagonal` |
| `L_Landmark_Traditional_01` | 블록아웃 완료 | 147 | `PHOTO_Axis`, `PHOTO_Diagonal`, `PHOTO_OutsideGate` |
| `L_CitySquare` | 블록아웃 완료 | 120 | `VIEW_Ending`, `VIEW_Diagonal`, `SMITH_Stand` |

세 맵 모두 `BlockingStarterPack` 프리미티브로 절차 생성했고, 아웃라이너 폴더로 구분해뒀다
(`00_Env` / `10_Ground` / `20_*` …). 오렌지 큐브 마커는 **사람이 서는 자리**를 뜻한다 —
피사체 인식이 들어오면 `UGPhotoSubjectComponent` 부착 위치를 잡는 기준으로 쓰고, 그 뒤 지운다.

### `L_TavernMain` 구조 (2026-09-05 재구축, PR #123)

원래 주점은 지하에 작은 방 여럿으로 쪼개져 좁았고, 그 뒤 한 번 넓은 2층으로 다시 지었더니
이번엔 중세 골목의 허름한 주점이 아니라 프랜차이즈 매장처럼 읽혔다. **좁고 높은 목조 3층**으로
다시 지었다. 액터 이름은 `Tav_` 접두어.

| | 범위 |
|---|---|
| 건물 footprint | `X 620~1300`, `Y 0~1300` (6.8×13m) |
| 실내 | `X 642~1278`, `Y 22~1278` |
| 층고 | 285 (각 층). 1층 바닥 0 / 2층 313 / 3층 626 |

- **용도**: 1층 홀 + 다찌, 2층 침실, 3층 창고
- **정문** 남쪽 `X 1120~1280`. 서쪽 벽 `Y 90~250`에 창(화분 자리)
- **계단** 동쪽 `X 1100~1268`을 11단씩 두 번. 층 바닥에 계단실 구멍 `X 1080~1322`, `Y 300~795`
- **다찌**는 동쪽 벽에 붙은 일자 카운터(`X 880~1278`, `Y 850~960`)다. 주인장이 드나드는 통로는
  **서쪽 벽 쪽** `X 642~880`. 카운터를 동쪽 벽까지 붙이지 않으면 계단(`X 1100~1268`)과 X가 겹쳐
  통로가 아예 막힌다 — 처음에 이걸로 한 번 막혔다. 카운터 뒤 주인장 공간은 `Y 960~1240`
- **게임플레이 지점**: `PlayerStart` (1200, 120, 88) / `GQuestReachTrigger` (1000, 300, 90) /
  화분 자리 `GItemPlacementPoint` (668, 170, 130) — 서쪽 창턱 / `BP_Smith` (810, 270, 88)
- 건물 주위로 같은 모양의 이웃집(`Nb*`)이 골목을 이룬다. 문은 전부 닫혀 있다

> **`BP_Smith`의 피벗은 캡슐 중심(허리)이다.** Z=0에 놓으면 바닥에 절반 파묻힌다. Z=88로 둘 것.

> **주점 바닥과 랜드스케이프가 둘 다 Z=0이라 겹쳐 있었다.** 실내에서 나무 바닥 대신 지면이
> 비쳐 보인다. 지면을 −20으로 내려 해결했으니, 이 맵에서 지면 높이를 다시 만질 때 주의할 것.

> `GItemPlacementPoint`의 `PlacementID`가 비어 있었다. 배치 기록이 이 ID로 저장되므로 비어
> 있으면 레벨 재입장 시 복원이 어긋난다. `Tavern_FlowerPot`으로 채웠다.

> 1층 실내 배치(가구·조명)는 PR #123 머지 후 에디터에서 따로 손봤다. 위 수치는 건물 골조와
> 게임플레이 지점 기준이다.

**남은 마감 (에디터 작업)**
- `L_TavernMain` — NavMesh 없음. 스미스가 이동해야 한다면 필요하다
- ~~`L_Landmark_Museum_01` — 광장 바닥이 넓고 단조롭다. 진입 동선에 단차나 식재를 더할 것~~
  ✅ 정리 완료 (2026-09-05). 축을 따라 걸으면 연못 위를 그대로 지나가던 것을 고쳤다 —
  수면을 좌우 두 개로 나누고 가운데에 코즈웨이를 냈다. 광장(20) → 전정(40) → 코즈웨이(40) →
  계단(60·80·100·120) → 포디움(120)으로 20씩 오른다. 화단 열과 포장 줄눈으로 바닥을 끊었다.
  새로 놓은 것은 전부 높이 120 이하 — `Photo_Museum`이 프레임 판정이라 시야를 막으면 안 된다
- `L_Landmark_Traditional_01` — 지붕은 맞배 + 계단식 합각벽으로 근사했다. 팔작지붕으로 갈 거면
  박스로는 사다리꼴이 안 되니 전용 메시가 필요하다
- `L_CitySquare` — `Holo_*`는 `MI_DevSkyBlue` 더미다. 머티리얼·이펙트 교체 필요
- `L_Landmark_SkySpire_01` — 엘리베이터 BP + `ITEM_SKY_001` 배치 (Stage 7)

### 피사체 인식 — ✅ 코드 완료 (에디터 배치 대기)

**해결한 것:** 사진의 `SubjectID`가 **촬영 당시 플레이어가 있던 좌표**에서 왔다.
그래서 한 레벨 안에서 "달동네를 찍었나 아파트를 찍었나"를 구분할 수 없었다. 어디를 향해
찍든 그 좌표의 `PhotoSubjectID` 하나로 기록됐다.

**방식: 피사체마다 컴포넌트를 붙이고, 촬영 프레임 안의 점유율로 판정한다.**

```
UGPhotoSubjectComponent                 SceneComponent. SubjectID / MinScreenCoverage /
                                        ScoreWeight / BoxExtent 보유
UGPhotoSubjectRegistrySubsystem         WorldSubsystem. BeginPlay에 자기등록 —
                                        셔터 때 전체 액터 스캔을 피한다
UGCameraComponent::ResolveSubject()     아래 순서로 판정, FName 반환
UGCameraComponent::ResolveSubjectID()   모드를 적용해 최종값 결정. 디지캠은 이것만 부른다
```

1. **카메라가 박스 안이면 탈락.** 그 안에 서 있는 것과 그것을 찍는 것은 다르다
2. 박스 8꼭짓점을 NDC로 투영 — 카메라 뒤 꼭짓점은 버린다
3. 화면 밖을 잘라낸 사각형 넓이 → **화면 점유율** (`MinScreenCoverage` 미만이면 탈락)
4. 중심·8꼭짓점 **방향**으로 트레이스하되 **박스에 들어가기 직전까지만** 본다 →
   **보이는 비율** (`MinVisibleRatio` 미만이면 탈락)
5. `점유율 × 중앙 근접도 × 보이는 비율 × ScoreWeight`로 1등 채택
6. 기준 미달이면 `NAME_None`

**1번이 없으면 고치려던 버그가 되살아난다.** 달동네처럼 플레이어가 그 안을 걸어다니는 지역은
박스 안에서 어느 방향을 보든 점유율이 100%로 잡혀서, 하늘을 찍어도 그 피사체가 1등이 된다.
실측에서 정상에서 하늘을 향해도 `Photo_House`가 16.8%로 잡혔다.

**4번을 꼭짓점까지 재면 안 된다.** 지형에 파묻힌 아래쪽 네 점이 늘 가려진 것으로 잡혀서
눈에 뻔히 보이는 건물이 "안 보인다"고 판정된다. 근접면까지만 재면 피사체 자신의 지오메트리가
가림으로 잡히는 일도 없다.

**점유율만으로는 원경이 안 걸러진다.** 언덕 너머로 삐죽 보이는 아파트(점유율 15.9~24.0%)와
정상에서 탁 트인 채로 마주 본 아파트(26.4%)가 넓이로는 거의 같다. 갈리는 건 **보이는 비율**로,
각각 11~22% / 56%였다. `MinVisibleRatio` 기본값 0.25는 여기서 나왔다.

**`SM_Cube` 수십 개로 흩어진 블록아웃 건물이 있으므로 바운즈는 컴포넌트 자신의 박스가 기본이다.**
오너 액터 하나가 통째로 피사체인 경우에만 `bUseOwnerBounds`를 켠다.

**전환은 단계적이다.** `UGCameraComponent::SubjectResolution`:

| 모드 | 동작 |
|---|---|
| `FrameThenPlace` (기본) | 프레임 판정 우선, 없으면 좌표의 `PhotoSubjectID`로 떨어진다 |
| `FrameOnly` | 프레임 판정만. 모든 레벨에 피사체를 배치한 뒤 여기로 옮긴다 |
| `PlaceOnly` | 예전 방식. 문제 추적용 비상구 |

기본값이 `FrameThenPlace`라 **피사체 컴포넌트를 아직 배치하지 않은 레벨에서도 기존 퀘스트가
그대로 돌아간다.** 배치가 끝난 뒤 `FrameOnly`로 옮기면 "아무 데나 보고 찍어도 목표가 진행되는"
문제가 사라진다.

중앙 라인트레이스 한 발이나 격자 트레이스로도 되지만 그 둘은 **"화면에 얼마나 크게
담겼는가"를 모른다.** 멀리 점처럼 찍힌 것과 화면을 꽉 채운 것이 동점이 된다.
앞으로 올릴 것들 — 사진 평가/등급, 스미스의 "너무 멀리서 찍었네" 류 반응,
DSLR 초점 대상 선정, 셰이드가 사진에 찍히는지 여부 — 이 전부가 이 점수 위에 얹힌다.
싸게 시작하면 그때 판정부를 다시 쓰게 된다.

**붙는 자리는 한 줄이다.** `SubjectID`라는 한 겹을 둔 덕분에 퀘스트 판정 로직은 그대로다.

```cpp
FPhotoData NewPhoto = Metadata;
// 프레임 안의 피사체가 잡히면 그쪽이 우선, 없으면 좌표 기본값을 그대로 쓴다
if (const FName Resolved = ResolveSubject(); !Resolved.IsNone())
{
    NewPhoto.SubjectID = Resolved;
}
```

> ⚠️ **좌표 방식을 지우지 말 것.** 피사체를 하나도 안 심은 레벨(들판, 주점)은 지금처럼
> 좌표값으로 동작하고, 심은 레벨만 새 방식이 이긴다. 기존 콘텐츠도 세이브도 안 건드린다.

이게 들어오면 `L_Residential_01` 하나에 `Photo_House`(골목 저층)와
`Photo_Apartment`(언덕 너머 원경)를 같이 둘 수 있다. 좌표를 나눌 필요도, 레벨을 쪼갤
필요도 없다 — 위 「촬영 대상 지정」의 *"레벨을 나눌지 피사체 조준을 도입할지"* 에 대한 답이다.

> 남은 검증: **꽃을 줍지 않고 주점 이동을 시도했을 때 실제로 거부되는지** (「Stage 0 · 퀘스트 분할」 참고)

> ⚠️ **패키지에서는 메인메뉴·설정창을 볼 수 없다.** `TAG_Widget_MainMenu` / `TAG_Widget_PressAnyKey`를
> 푸시하는 코드가 없고, `GuestPlayerController::BeginPlay`가 시작하자마자 `GameHUD`를 띄운다.
> `UGuestMainMenuWidget::OnNewGameClicked()` / `HasSaveData()`도 TODO 상태다. 프론트엔드 흐름
> 담당자에게 공유 필요.

### 기타
- ~~노션 「퀘스트 흐름 개요」의 `Q_S_SMT_*` 표기를 `Q_Smith_*`로 갱신~~ ✅ 2026-10-23 — 「퀘스트 흐름 개요」·「스미스」·「Q_Smith_001」 세 페이지를 이 문서 기준으로 갱신
- ~~노션 「퀘스트 흐름 개요」에 꽃 퀘스트(`Q_Field_001`) 추가~~ ✅ 2026-10-23 — `Q_Field_001`/`Q_Field_002` 행과 스미스 첫 등장 시점(화분 배치 나레이션 뒤 하루 경과)을 반영
- 각 Stage별 `RequiredStoryProgress` / `StoryProgressOnComplete` 실제 값 확정 후 `DT_QuestData`와 대조
- ~~사진 목표 판정 기준 확정 (선행작업 C)~~ ✅ 장소 단위(한 좌표 = 한 피사체)로 확정
- ~~날짜 진행 트리거 확정 (선행작업 D)~~ ✅ 나레이션 종료 시점으로 확정, 실측 확인 완료
- **`WBP_Narration`의 `Anim_ScreenFadeIn` / `Anim_ScreenFadeOut`** — 없어서 현재 컷 전환이다.
  페이드가 붙으면 NPC 등장 순간이 더 자연스럽게 가려진다
- **단계 단위 스토리 진행도** — `FQuestStepData`에 `StoryProgressOnComplete` 추가
  - 지금은 `FQuestData`(퀘스트 단위)에만 있어서, 한 퀘스트 중간에 무언가를 해금하려면
    퀘스트를 쪼개는 수밖에 없다 (Stage 0의 `Q_Field_001` 분할이 그 사례)
  - 퀘스트 체인이 길어지면 "쪼개기"만으로는 관리가 어려워진다. 그때 도입할 것
- **`FOnShutterDenied` 이름 정리** — 실제로는 *이동* 거부 시에만 발생한다.
  기존 BP 바인딩을 깨지 않으려 이름을 그대로 뒀다. `BTN_Shutter`(실제로는 이동 버튼)도 같은 빚
- `BP_GuestNPC_Woman`은 **테스트용 NPC**다. 대화 데이터(`dialogue_asset`)가 비어 있는 것은
  정상이다 — 끊긴 채 남아 쿡 경고를 내던 `DA_NPC_Woman_Dialogue`는 PR #127에서 지웠다

### 패키징 (2026-09-05, PR #126)

한 번 돌려 기준선을 잡고 설정을 좁혔다. **빌드·쿡·스테이징·아카이브까지 통과하고, 패키징본을
실행해 들판 진입 → 주점 이동 → 디지캠·대화·나레이션 위젯까지 동작을 확인했다.**

| | 기준선 | 정리 후 |
|---|---|---|
| 크기 | 2.32 GB | 2.12 GB |
| 쿡 경고 | 10,643 | 2 |
| 에러 | 0 | 0 |

기준선 경고 10,643개 중 10,638개가 **쓰지 않는 마켓 에셋 팩 하나**(`IdaFaber/Demo/Animations`)에서
나왔다. `bCookAll`이 켜져 있어 프로젝트 전체를 굽고 있었다.

- `bCookAll` → `False`, `bSkipEditorContent` → `True`
- `MapsToCook`에 데모 맵 7개를 명시. `Maps/Dev` 아래 개발용 레벨(L_Dev_Features·L_Dev_AssetGallery)은 굽지 않는다
- `DirectoriesToAlwaysCook`에 `/Game/UI` `/Core` `/Quest` `/Character` `/Environment/Sky` `/Items` `/Skills` `/GAS` `/WwiseAudio` 추가 (2026-10-24 폴더 정리로 `/Data` → `/Quest` `/Character` `/Environment/Sky`)

> 마지막 항목이 필요한 이유는 **이 폴더들이 맵에서 하드 참조되지 않기 때문**이다.
> `GuestUISettings`의 위젯 매핑, `GlobalDefaultGameMode`, 나레이션·퀘스트 데이터는 설정과
> 소프트 경로로만 닿는다. 빠지면 패키징본에서 위젯이 안 뜬다. 맵을 늘릴 때 함께 볼 것.

> 기존 `MapsToCook`이 `/Game/maps/Test`를 가리키고 있었는데 **그런 경로는 없다**
> (당시 실제 경로는 `/Game/maps/TestLevel/Test`, 2026-10-24 정리 후 개인 테스트 맵은 지우고 `/Game/Maps/Dev/L_Dev_Features`로 통합). 쿡마다 경고가 찍히고 있었다.

**남은 문제였던 것:** 패키징본에 **Wwise 사운드뱅크가 하나도 들어가지 않았다**(`.bnk`/`.wem` 0개,
실행 로그에 `Audio Device Manager Initialization Failed!`). 이 설정 변경 탓이 아니라
기준선에도 0개였다 — 원래부터 그렇다.

> **확인 결과 (2026-10-23, 5.8에서 쿡·스테이징·실행까지 재검증).**
> - `.bnk`/`.wem` 0개는 **정상이다.** 이 Wwise 통합(2025.1)은 뱅크를 이벤트 에셋 안에 인라인 벌크 데이터로 굽는다
>   (쿡 로그 `Wwise [BGM_EX]: Cooking BGM.bnk [Bulk Data, Inline, 35136295 bytes]`, 쿡된 `BGM_EX.uexp`가 35MB). 느슨한 파일 수로 판단하면 안 된다.
> - 패키징본 실행 로그: `Wwise SoundEngine successfully initialized` → `Audiokinetic Audio Device initialized`. 사운드 엔진은 산다.
>   `Audio Device Manager Initialization Failed!`는 `AudioRouting=EnableWwiseOnly`가 언리얼 자체 믹서를 끄면서 찍히는 줄이라 무관하다.
> - **진짜 원인은 재생 요청이 없다는 것.** `UGuestSoundSubsystem::PlayGlobalSound`를 부르는 C++가 없고 블루프린트 쪽 호출자는
>   `WBP_GuestCommonButton`·`WBP_GuestOptionWidget`·`WBP_GuestMainMenuWidget`(BGM_EX는 여기뿐)이다. 패키징본에서는 메인메뉴가
>   안 뜨므로 들판→주점 흐름에서 Wwise 이벤트가 하나도 포스트되지 않는다(실행 로그에 LoadBank/PostEvent 0건).
> - 정리한 것: `AkSettings.RootOutputPath`를 `../Guest_WwiseProject/SoundBanks`(옛 ProjectInfo.json 하나뿐, 기동마다 `Error while decoding json`)에서
>   wproj와 같은 `GeneratedSoundBanks`로 바꿨다. 소리를 내려면 **맵 진입 시 BGM/앰비언스를 포스트하는 쪽을 만들어야 한다** — 어떤 곡을 어디서 틀지는 기획 결정.

### 콘텐츠 폴더 구조 (2026-10-24 정리)

에셋이 `Assets/`·`Fab/`·`BlockingStarterPack/` 세 곳에 흩어지고 데이터 에셋이 쓰는 곳과 떨어져 있어 한 번에 정리했다. 모든 이동은 에디터(MCP)로 했고 리다이렉터는 남기지 않았다.

| 폴더 | 내용 |
|---|---|
| `Core/` | 게임모드·게임스테이트·PC·PS, `Input/`(IA·IMC·`DA_GInputConfig`) |
| `Character/` | `Player/`(BP·ABP·블렌드스페이스·시퀀스·`Notifies/`·`DA_GuestCharacterConfig`·`RT_Digicam`), `NPC/`(BP_Smith·NPCBase·Woman, `AI/`, 스케줄·시야 DA), `Enemy/`(`GuardDog/`, `AfterImage/`, `EQS/`, 공용 `BB_GuestEnemy`) |
| `GAS/` | `Abilities/`, `Effects/`(GE_*), `Data/`(DA_*_GAS, `DT_GCharacter_BaseStats`) |
| `Skills/` | `DA_Skill_*` (AssetManager 스캔 경로 `/Game/Skills`) |
| `Items/` | `Core/`, `Definitions/`(AssetManager 스캔 경로), `Visuals/` |
| `Quest/` | `DT_QuestData`, `Dialogue/`(DT_Smith·DA_Smith_Dialogue), `Narration/`(DA_Narration_*) |
| `Environment/` | `Props/`(Door·StreetLight, 테스트 메시 포함), `Sky/`(BP_SpacetimeSun·커브·`DT_SpacetimeData`), `Blockout/`(M_Blockout·MI_Blockout_*) |
| `UI/` | `Layout/`, `Frontend/`(메인메뉴·PressAnyKey·DemoEnd), `HUD/`(GameHUD·프롬프트), `Inventory/`, `Digicam/`, `Dialogue/`(+Narration), `Option/`, `Save/`, `Quest/`, `Common/`(버튼), `Debug/` |
| `VFX/` | 머티리얼(M_Hologram 등), `BP_ItemPlacementGhost`, `Textures/` |
| `Maps/` | `Earth/`, `Beyond/`, `Test/`(개인 테스트 맵, 쿡 제외) |
| `Sound/`, `WwiseAudio/` | Wwise 이벤트·RTPC·사운드 DA / Wwise가 관리하는 폴더. 손대지 않는다 |
| `ThirdParty/` | 외부 팩: `IdaFaber`, `MAEBeechForest`, `GermanShepherd`, `BlockingStarterPack` |
| `Fab/` | Fab 플러그인 임포트 루트. 팩 폴더명만 짧게(`ArizonaRed`, `Rhododendron`) |

- 참조 0인 템플릿 잔재 13개는 삭제했다(`CR_Mannequin_Procedural`, `MF_Mannequin*` 3, `NewAnimMontage`, `SM_SkySpire_Model`, `M_Test`, `T_Test`, `WBP_MenuButton`, `WBP_DigicamHUD`, `WBP_GameHUD`, `WBP_TimePrompt`, `PM_Character`).
- 경로를 쓰는 설정·코드도 같이 바꿨다: `DefaultEngine.ini`(기본 맵·시작 맵), `DefaultGame.ini`(MapsToCook, DirectoriesToAlwaysCook, 위젯 매핑, AssetManager 스캔 경로), `GQuestSubsystem`/`GSpacetimeSubsystem`의 데이터 테이블 경로.
- 새 에셋을 둘 때: 외부 팩은 `ThirdParty/`, Fab에서 받은 것은 `Fab/` 그대로, 데이터 에셋은 그걸 쓰는 기능 폴더 안에.
