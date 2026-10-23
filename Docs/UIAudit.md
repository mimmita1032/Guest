# UI(WBP) 전수 감사 — 2026-10-24

`Content/UI` 아래 위젯 블루프린트 41개를 구조(위젯 트리·속성 덤프)와 디자이너 화면 캡처로 훑었다.
목적은 UI 디자인 가이드를 세우기 전에 "무엇을 다시 만들고, 무엇을 손보고, 무엇을 그대로 둘지" 나누는 것.

## 한 줄 평가

- **C++ 골격은 좋다.** 태그 기반 스택(`GuestUISubsystem` + `WBP_PrimaryLayout`의 스택 5개), `UGuestActivatableBase`/`UGuestCommonButton`(사운드 연동), CommonUI 계열을 제대로 쓰고 있다. 다시 짤 이유가 없다.
- **WBP 층은 와이어프레임 단계다.** 41개 전부 회색 박스·기본 폰트·기본 텍스트 수준이고, 스타일 에셋(`CommonTextStyle`·`CommonButtonStyle`·`CommonBorderStyle`)·폰트·UI 텍스처가 **하나도 없다**(UI가 참조하는 외부 에셋은 뷰파인더 머티리얼 1개뿐). "짜친다"는 느낌의 원인은 개별 위젯이 아니라 **공통 스타일 층이 없는 것**이다.
- 그래서 재작업 순서는 위젯 하나씩이 아니라 **디자인 가이드 → 공통 스타일 에셋 → 위젯 적용** 순이어야 한다.

## 공통 문제 (41개에 걸쳐 반복)

| 문제 | 규모 | 왜 문제인가 |
|---|---|---|
| 스타일 에셋·폰트·텍스처 없음 | 전부 | 색·폰트·여백이 위젯마다 인라인이라 톤을 바꾸려면 41개를 다 연다 |
| `CanvasPanel` 루트 + 절대 좌표 | 16개 (오프셋 하드코딩 29곳) | 해상도·DPI 바뀌면 깨진다. 예: HUD 체력바 `Top=940` |
| 자동 이름(`TextBlock_57`, `Overlay_0`) | 95개 위젯 | 블루프린트·C++에서 참조할 때 의미를 모른다 |
| 기본 텍스트 "Text Block" 잔존 | 20곳 | 런타임에 바인딩이 안 되면 그대로 보인다 (갤러리 탭에 4개) |
| 한글 위젯 이름(`사운드`, `그래픽입니다`, `마스터볼륨`) | 9개 | 이름이 내용 설명이 되어 있어 역할이 안 보이고, 리네임 시 바인딩이 깨진다 |
| 하드코딩 한글 텍스트 | 12 위젯 | 로컬라이즈 불가. 넥스트페스트 영어 빌드가 필요하면 전부 손대야 한다 |
| 일반 `Button`/`TextBlock` 사용 | Button 13, TextBlock 33 | `CommonButtonBase`/`CommonTextBlock`가 아니면 스타일 에셋과 패드 포커스가 안 먹는다 |
| 빈 위젯 | `WBP_DigiTab_Items`, `WBP_DigiTab_Skills` (위젯 0개) | 탭은 있는데 내용이 없다 |
| 플레이스홀더 패널 | 옵션 `Controls`/`GamePlay`/`Graphics` ("입력입니다" 텍스트 1개) | 기능이 없다 |
| 같은 구조 복제 | `SaveBoard`/`LoadBoard`, `EquipSlot`/`QuickSlot`, `InteractionPrompt`/`PlacementPrompt`, `BarDialogue`/`NPCDialogue` | 한쪽만 고쳐지는 사고가 난다 |

## 위젯별 판정

판정: **재제작** = 비주얼·레이아웃을 새 가이드로 다시 만든다(C++ 부모는 유지) / **손보기** = 구조는 두고 스타일 적용·이름 정리 / **유지** = 그대로 / **신규** = 지금 비어 있어 새로 만들어야 한다.

### 공통·레이아웃
| 위젯 | 현황 | 판정 |
|---|---|---|
| `Layout/WBP_PrimaryLayout` | 스택 5개(GameHUD·Frontend·GameMenu·Modal·BarDialogue). 구조 핵심 | 유지 |
| `Common/WBP_GuestCommonButton` | SizeBox + InputActionWidget뿐, 비주얼 없음 | 재제작 — `CommonButtonStyle` 에셋 기반으로 |
| `Common/WBP_GuestOptionTabButton` | Border + 탭 이름. 폰트 1·15 혼재 | 재제작 — 탭 스타일 |
| `Common/WBP_GuestOptionTabList` | HBox만. 구조 | 유지 |

### HUD·프롬프트
| 위젯 | 현황 | 판정 |
|---|---|---|
| `HUD/WBP_GuestGameHUDWidget` | 체력·배터리 `ProgressBar` 기본 파랑, "Text Block" 2개, 캔버스 절대좌표 5곳 | 재제작 — 디지캠 액정 콘셉트의 핵심 화면 |
| `HUD/WBP_InteractionPrompt` | 캔버스 + 텍스트 1개 | 손보기 → `PlacementPrompt`와 **하나로 통합** |
| `HUD/WBP_PlacementPrompt` | 텍스트 1개 "[F] 내려놓기" (부모 `UserWidget`) | 위와 통합 후 삭제 |
| `Quest/WBP_QuestTracker` | 캔버스 + VBox | 손보기 |
| `Quest/WBP_ObjectiveEntry` | TextBlock + CheckBox 기본 | 손보기 — 체크박스 스타일 |

### 디지캠 메뉴
| 위젯 | 현황 | 판정 |
|---|---|---|
| `Digicam/WBP_DigicamMenu` | 일반 `Button` 8개 + 하드코딩 탭 이름, 자동 이름 11개, 좌측 탭 리스트가 `CommonTabList`가 아님 | 재제작 — `WBP_GuestOptionTabList`와 같은 탭 리스트 구조로 |
| `Tabs/WBP_DigiTab_Camera` | 뷰파인더 Image + 일반 `Button`("SNAP") | 재제작 |
| `Tabs/WBP_DigiTab_Collection` | TextBlock/CommonTextBlock 혼재, 기본 텍스트 4개 | 재제작 |
| `Tabs/WBP_DigiTab_Gallery` | ListView + 흰 박스, "Text Block" 4개 | 손보기 — 바인딩 확인 후 스타일 |
| `Tabs/WBP_DigiTab_PhotoEntry` | 썸네일 + 연도. 깊이 4 | 손보기 |
| `Tabs/WBP_DigiTab_Quest`, `WBP_QuestHeader` | 구조만 있음 | 손보기 |
| `Tabs/WBP_DigiTab_Save` | TextBlock(크기 150) 플레이스홀더 | 재제작 — `SaveBoard`를 탭 안에 넣을지 결정 |
| `Tabs/WBP_DigiTab_Items`, `WBP_DigiTab_Skills` | **비어 있음** | 신규 |

### 대화·나레이션
| 위젯 | 현황 | 판정 |
|---|---|---|
| `Dialogue/WBP_BarDialogue` | 캔버스 절대좌표 5곳, 기본 텍스트 2개. 구조는 좋음 | 손보기 |
| `Dialogue/WBP_NPCDialogue` | `BarDialogue`와 트리가 동일 | 손보기 — 공통 부모 WBP 하나로 두고 둘은 배치만 다르게 |
| `Dialogue/WBP_DialogueChoice` | CommonButton + 텍스트 | 손보기 |
| `Dialogue/WBP_Narration` | 일러스트 Image + 텍스트 + 버튼 | 손보기 |

### 인벤토리
| 위젯 | 현황 | 판정 |
|---|---|---|
| `Inventory/WBP_Inventory` | 캔버스 2개, 장비 4칸 + 퀵슬롯 4칸 회색 박스, 그리드 | 재제작 — 레이아웃부터 |
| `Inventory/WBP_InventoryContextMenu` | 일반 `Button` 1개("놓기"), 부모 `UserWidget` | 재제작 |
| `Inventory/WBP_InventorySlot`, `WBP_InventoryItem` | 단색 Border/Image | 손보기 — 공통 슬롯 스타일 |
| `Inventory/WBP_EquipSlot`, `WBP_QuickSlot` | 트리 동일(Image_BG + Overlay) | 손보기 — 하나의 슬롯 템플릿으로 통합 |

### 옵션·세이브·프론트
| 위젯 | 현황 | 판정 |
|---|---|---|
| `Option/WBP_GuestOptionWidget` | 탭 리스트 + 스위처 + 블러. 구조 좋음 | 손보기 |
| `Option/WBP_GuestOptionSoundPanel` | 34개 위젯, 자동 이름 15, 한글 이름 6, 기본 슬라이더 | 재제작 — "설정 행" 템플릿 WBP 하나 만들어 반복 |
| `Option/WBP_GuestOptionControls`·`GamePlay`·`Graphics` | 플레이스홀더 텍스트 1개 | 신규 (데모 범위면 Graphics 해상도·전체화면 정도만) |
| `Save/WBP_SaveBoard`, `WBP_LoadBoard` | 트리 동일, 일반 `Button`("닫기") | 재제작 — 하나로 합치고 모드(저장/불러오기) 전환 |
| `Save/WBP_SaveLoadSlot` | 일반 `Button`, 폰트 25·15 | 손보기 |
| `Frontend/WBP_GuestMainMenuWidget` | "Title" 텍스트 + 회색 버튼 4개 + 블러 | 재제작 (패키징본에선 아직 안 뜨므로 우선순위 낮음) |
| `Frontend/WBP_GuestPressAnyKey` | 텍스트 1개(174pt) | 손보기 |
| `Frontend/WBP_DemoEnd` | 텍스트 + 버튼 2개 | 손보기 |
| `Debug/WBP_DebugTime` | 디버그용 | 유지 |

집계: 재제작 13 · 손보기 20 · 신규 5 · 유지 3 (통합으로 줄어드는 것 4).

## 재작업 순서 제안

1. **UI 디자인 가이드 결정** — 아래 「가이드에서 정할 것」을 먼저 답한다. 이게 없으면 위젯을 아무리 고쳐도 또 흩어진다.
2. **공통 스타일 에셋 세트** — `UI/Styles/`에 `TS_*`(CommonTextStyle 4~5단계), `BS_*`(CommonButtonStyle 기본·탭·슬롯), `BRD_*`(CommonBorderStyle 패널·툴팁), 폰트 1~2종, 9-slice 텍스처. 그리고 `WBP_GuestCommonButton`·탭 버튼·설정 행·슬롯 템플릿 4개를 이 스타일로 다시 만든다.
3. **HUD + 디지캠 메뉴** — 플레이어가 가장 오래 보는 화면. 액정 콘셉트를 여기서 확정한다.
4. **대화·나레이션** — 스타일 적용 위주.
5. **인벤토리·세이브·옵션** — 레이아웃 재설계와 통합.
6. **메인메뉴·데모엔드** — 마지막.

각 단계에서 캔버스 절대좌표는 `Overlay`/`VerticalBox` + 앵커로 바꾸고, 자동 이름은 `역할_내용` 규칙(`Txt_SpeakerName`, `Btn_Confirm`)으로 정리하며, 하드코딩 텍스트는 스트링 테이블로 뺀다.

## 가이드에서 정할 것 (사용자 결정)

1. **콘셉트**: 디지캠 "액정 화면" 룩(HUD·메뉴 전체를 카메라 UI처럼)으로 통일할지, HUD만 액정이고 메뉴는 일반 다이제틱 외 UI로 둘지.
2. **폰트**: 한·영 모두 쓰므로 한글 포함 폰트 1종(예: Pretendard, Noto Sans KR) + 숫자/영문 강조용 1종. 라이선스 OFL 확인 후 `Docs/AssetLicenses.md`에 기록.
3. **색**: 기본 전경·배경·강조(디지캠 녹색/주황 중 하나)·경고 4색. 실사 배경 위에서 읽혀야 하므로 반투명 어두운 패널 + 밝은 글자가 기본.
4. **기준 해상도와 스케일 규칙**: 1920×1080 기준, DPI 커브로 4K 대응. 캔버스 절대좌표 금지.
5. **입력**: 패드 지원 여부(지원하면 포커스 비주얼이 필수 → CommonUI 스타일에서 Hover/Focus 상태 정의).
6. **로컬라이즈**: 영어 빌드를 낼지. 내면 지금부터 스트링 테이블.

## 자료

- 트리·속성 덤프와 디자이너 캡처 41장은 세션 작업 폴더에 있다(리포지토리 외부). 필요하면 `Docs/UI/` 아래로 옮긴다.
