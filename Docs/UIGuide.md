# UI 디자인 가이드 (초안, 2026-10-24)

`Docs/UIAudit.md`의 결론을 받아 UI를 다시 만들 때 따르는 기준이다. 결정 사항은 팀장 확인을 거친 것이고,
「결정 대기」로 표시한 항목은 목업을 보고 확정한다.

## 1. 콘셉트 — 2000년대 초 디지털카메라·캠코더 UI

이 게임의 UI는 플레이어가 들고 있는 디지캠의 액정이다. 통일의 단위는 "액정 프레임"이 아니라
**타이포·색·아이콘 어법**이다. 화면 종류별로 적용 강도가 다르다.

| 층 | 화면 | 적용 강도 |
|---|---|---|
| HUD(촬영 중) | 게임 HUD, 상호작용·놓기 프롬프트, 퀘스트 트래커 | **완전한 액정 룩.** 코너 브래킷, 배터리 아이콘+잔량 숫자, REC 점, 날짜 스탬프. 체력은 배터리처럼 보인다 |
| 메뉴 | 디지캠 메뉴·탭, 인벤토리, 저장/불러오기, 옵션, 메인메뉴 | 카메라 내장 메뉴 레이아웃(좌측 세로 탭 + 우측 리스트, 선택 행 앰버 하이라이트). 프레임은 두르지 않는다 |
| 이야기 | 바 대화, NPC 대화, 나레이션, 데모 엔드 | 가장 절제. 하단 자막 띠 하나. 본문 폰트와 색만 공유 |

하지 말 것: 모든 화면에 액정 프레임·스캔라인·노이즈를 두르는 것(질리고 안 읽힌다), 메뉴에 픽셀 폰트로 긴 문장 쓰기.

## 1-1. 디지캠은 라무스의 카메라다 (서사와 UI의 연결)

라무스는 현실에서 사진작가였고 2010년 전후에 죽었다. 플레이어가 보는 이 UI는 **그가 생전에 쓰던
2000년대 디지캠의 액정**이다. HUD의 REC·배터리·날짜 스탬프는 장식이 아니라 그 카메라의 표시다.
이 한 줄이 이후 모든 UI 결정의 근거다 — 액정에 없을 법한 요소는 넣지 않는다.

## 1-2. 용어 (2026-10-24 확정)

스토리 문서의 어휘를 그대로 쓰고, 초기 기획 초안의 말(소낙·여기/저기·수거·귀가)은 버린다.
UI 문자열·퀘스트 목표·나레이션·문서·코드 주석 전부 이 표를 따른다. 코드 식별자(Quest, Spacetime, Travel)는 바꾸지 않는다.

| 개념 | 한국어 UI | 영어 빌드 | 쓰지 않는 말 |
|---|---|---|---|
| 이세계 | 정원 (세피로트의 정원) | the Garden | 여기 |
| 현실 세계 | 현실 | Reality | 저기 |
| 주점 | 주점 Guest | the Guest | — |
| NPC가 맡기는 일 | 의뢰 | Request | 퀘스트 (UI 표기에서만 제외) |
| 시공간 지점 | 좌표 | Coordinates | — |
| 좌표로 가기 | 이동 | Travel | 컬렉션 |
| 사진 찍기 | 촬영 | Shoot | 스냅 |
| 물건 얻기 | 획득 | Pick up | 수거 |
| 주점으로 돌아오기 | 귀환 | Return | 귀가 |

디지캠 탭: **카메라 / 이동 / 갤러리 / 아이템 / 의뢰 / 스킬 / 저장 / 불러오기**.
날짜 표기는 디지캠 스탬프 서식 `2010.05.12` 하나로 통일한다 (`FSpacetimeData::GetDateText`).
연도 숫자에 천 단위 쉼표를 넣지 않는다 — 숫자 폰트(DSEG)에 쉼표가 없어 네모로 깨진다 (`FSpacetimeData::FormatYear`).

## 2. 타이포그래피

| 역할 | 폰트 | 크기(1080p 기준) | 라이선스 |
|---|---|---|---|
| UI 라벨·메뉴 항목·버튼(한/영) | **Galmuri11** (굵게는 Galmuri11 Bold) | 22 / 26 / 32 | SIL OFL 1.1 — <https://github.com/Quiple/Galmuri> |
| 숫자(배터리·시계·카운터·날짜 스탬프) | **DSEG7 Classic** (14세그먼트가 필요하면 DSEG14) | 28 / 40 / 56 | SIL OFL 1.1 — <https://github.com/keshikan/DSEG> |
| 대화·나레이션 본문, 긴 설명 | **Pretendard Regular** (강조는 Medium까지만) | 28 본문 / 22 보조 | SIL OFL 1.1 — <https://github.com/orioncactus/pretendard> |

- 픽셀 폰트는 정수 배율로만 쓴다(11px 기준 ×2=22, ×3=33 근처). 흐려지면 액정 느낌이 죽는다.
- 폰트 파일은 `Content/UI/Fonts/`에 두고 `Docs/AssetLicenses.md`에 세 줄 추가한다(OFL 전문 동봉).
- 결정 대기: Galmuri11 vs Galmuri14(획이 굵어 더 또렷하지만 더 "게임기" 느낌).

## 3. 색

| 토큰 | 값 | 용도 |
|---|---|---|
| `Panel` | `#0B0D0F` @ 78% | 메뉴·자막 배경. 실사 배경 위에서 글자가 읽히는 최소 불투명도 |
| `Text` | `#F2F2EE` | 기본 글자 |
| `TextDim` | `#9AA0A6` | 보조 글자, 비활성 |
| `Accent` | `#FF9A1F` (앰버) | 선택 행, 포커스 테두리, 강조 숫자. **강조색은 이것 하나** |
| `Rec` | `#FF3B30` | REC 점, 경고, 체력 위험 |
| `Line` | `#F2F2EE` @ 25% | 구분선, 코너 브래킷 |

- 결정 대기: 강조색 앰버 vs 녹색(`#7CFF6B`, 캠코더 뷰파인더 느낌). 숲 배경 위 가독성 때문에 앰버를 권한다.
- 색은 전부 `CommonTextStyle`/`CommonButtonStyle`/`CommonBorderStyle` 에셋에만 둔다. 위젯 인라인 색 금지.

## 4. 레이아웃·해상도

- 기준 1920×1080, DPI 커브로 1280~3840 대응. **CanvasPanel 절대좌표 금지**, `Overlay`/`VerticalBox`/`HorizontalBox` + 앵커.
- 안전 영역 48px. HUD 요소는 네 모서리 브래킷 안쪽에 붙인다.
- 메뉴 그리드: 좌측 탭 열 240px, 우측 콘텐츠 최대 1200px, 행 높이 56px, 행 간격 8px.
- 위젯 이름은 `역할_내용`(`Txt_SpeakerName`, `Btn_Confirm`, `Img_Thumbnail`). 자동 이름 금지.

## 5. 입력 — 패드 지원 (Steam)

- 모든 상호작용 요소는 `UGuestCommonButton`(= `CommonButtonBase`) 기반. 일반 `Button` 금지.
- 상태 4개를 스타일 에셋에 정의: Normal / Hovered / **Focused**(패드) / Pressed / Disabled. 포커스는 앰버 테두리 2px.
- 입력 아이콘은 `CommonUI` 입력 액션 데이터 테이블 + 아이콘 세트(키보드·Xbox·PS). 프롬프트 텍스트에 `[F]`처럼 키를 박아 쓰지 않는다.
- 메뉴는 `CommonTabListWidgetBase`로 LB/RB 탭 전환.

## 6. 로컬라이즈 — 영어 빌드 (2026-10-24 파이프라인 가동)

원문은 한국어(ko), 대상은 영어(en). 스트링 테이블 대신 **표준 로컬라이즈 수집**을 쓴다. 조건은 하나다.
**사용자에게 보이는 문자열은 전부 `FText`** (C++는 `LOCTEXT`/`NSLOCTEXT`, 데이터 테이블·데이터 에셋·WBP의 텍스트 칸). `FString`과 `FText::FromString`은 수집되지 않는다.

| 단계 | 명령 (프로젝트 루트에서) | 산출물 |
|---|---|---|
| 수집 + 내보내기 | `UnrealEditor-Cmd.exe Guest.uproject -run=GatherText -config="Config/Localization/Game.ini;Config/Localization/Game_Export.ini"` | `Content/Localization/Game/Game.manifest`, `en/Game.po` |
| 번역 | `en/Game.po`의 `msgstr` 채우기 (초벌은 스크립트로, 톤 검수는 사람이) | — |
| 가져오기 + 컴파일 | `... -config="Config/Localization/Game_Import.ini;Config/Localization/Game_Compile.ini"` | `en/Game.archive`, `en/Game.locres` |

- 에디터에서 영어로 보려면 에디터 설정 → 지역·언어 → **게임 미리보기 언어**를 English로. 패키징은 `DefaultGame.ini`의 `CulturesToStage`(ko, en) 기준.
- 데이터 테이블 행을 MCP/스크립트로 넣을 때 텍스트는 `NSLOCTEXT("네임스페이스", "키", "원문")` 서식으로 넣어야 수집된다. 평문으로 넣으면 culture-invariant가 되어 영어가 안 붙는다 (나레이션 에셋에서 실제로 겪음).
- 픽셀 폰트는 라틴 폭이 좁아 영어가 짧아지므로 레이아웃은 한글 기준으로 잡으면 된다.

## 7. 공통 컴포넌트 (이 순서로 만든다)

1. 스타일 에셋 세트 `UI/Styles/` — `TS_Label`, `TS_LabelDim`, `TS_Number`, `TS_Body`, `BS_Button`, `BS_Tab`, `BS_Slot`, `BRD_Panel`, `BRD_Subtitle`.
2. `WBP_GuestCommonButton` 재제작 (라벨 + 선택 하이라이트 + 포커스 테두리).
3. `WBP_GuestOptionTabButton` 재제작 → 디지캠 메뉴와 옵션이 같은 탭 버튼을 쓴다.
4. `WBP_SettingRow` 신규 (라벨 + 값 + 슬라이더/토글) → 사운드·그래픽·입력 패널이 반복 사용.
5. `WBP_Slot` 신규 → 인벤토리·장비·퀵슬롯 통합.
6. `WBP_Prompt` 신규 → 상호작용·놓기 프롬프트 통합 (입력 아이콘 + 텍스트).

## 8. 참고

- 목업: `Docs/UI/ui_mockup.html` (브라우저로 열기, 토글로 강조색·픽셀 폰트·대화 본문 폰트 비교). 웹 버전 <https://claude.ai/artifact/H65Arm8Ky745rrc9muUDXm>. 심긴 폰트는 전부 OFL(라이선스 원문 동봉).
- 레퍼런스로 삼을 기기: 2000~2004년 소니 사이버샷·핸디캠, 캐논 IXUS의 OSD. 이미지는 저작권 때문에 리포지토리에 넣지 않는다.
