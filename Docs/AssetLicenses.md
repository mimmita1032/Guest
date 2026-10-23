# 에셋 출처·라이선스 대장

외부에서 들여온 에셋의 출처와 사용 조건을 한곳에 적는다. 넥스트페스트 출품·상용 배포 전에 이 표가 비어 있으면 안 된다.
새 에셋(팩·단품·사운드·폰트)을 프로젝트에 넣을 때는 **같은 PR에서 이 문서에 한 줄 추가**한다.

- 외부 팩은 `Content/ThirdParty/<팩이름>/`, Fab 플러그인으로 받은 것은 `Content/Fab/<팩이름>/`에 둔다 (「콘텐츠 폴더 구조」 참고).
- 라이선스 종류별 할 일은 아래 「라이선스 종류와 할 일」을 따른다.

## 현재 들어와 있는 외부 에셋 (2026-10-24 조사)

| 폴더 | 이름 | 제작자 | 출처 | 가격 | 라이선스 | 크레딧 | 들어온 날 / 넣은 사람 | 쓰는 곳 | 비고 |
| `UI/Fonts/Galmuri11`, `Galmuri11_Bold`, `Galmuri14` | Galmuri (갈무리) | Lee Minseo (Quiple) | [GitHub](https://github.com/Quiple/Galmuri) v2.40.4 | 무료 | SIL OFL 1.1 | 불필요(OFL 원문 `Docs/UI/LICENSE-Galmuri.txt` 동봉) | 2026-10-24 / 김기탁 | UI 라벨·메뉴·버튼 | 픽셀 폰트. 정수 배율로만 쓴다 |
| `UI/Fonts/DSEG7Classic`, `DSEG7Classic_Bold`, `DSEG14Classic` | DSEG | keshikan | [GitHub](https://github.com/keshikan/DSEG) v0.46 | 무료 | SIL OFL 1.1 | 불필요(원문 `Docs/UI/LICENSE-DSEG.txt`) | 2026-10-24 / 김기탁 | 숫자(배터리·시계·카운터) | 7·14세그먼트 액정 폰트 |
| `UI/Fonts/Pretendard_Regular`, `Pretendard_Medium` | Pretendard | Kil Hyung-jin | [GitHub](https://github.com/orioncactus/pretendard) v1.3.9 | 무료 | SIL OFL 1.1 | 불필요 | 2026-10-24 / 김기탁 | 본문(대화·나레이션 임시) | 극장 자막체 확정 시 교체 가능 |
| (문의 중) | DX영화자막 1·2 | (주)디엑스코리아 | [사이트](https://m.dxkorea.co.kr/goods/goods_view.php?goodsNo=1000000157) | 미정 | **문의 중** — 게임 임베딩 가능 여부 2026-10-24 게시판 질의 | 미정 | — | 대화·나레이션 자막 후보 | 메일로 배포하는 방식. 답변 오면 갱신 |
|---|---|---|---|---|---|---|---|---|---|
| `ThirdParty/IdaFaber` | Mechanic Girl | IdaFaber | [Fab](https://www.fab.com/listings/85698ecb-e60c-4882-a7e1-746345602c12) | 유료 (₩87,500~) | Fab 스탠다드 라이선스 | 불필요 | 2026-02-20 / 김기탁 | 플레이어·스미스·잔상 적 스켈레탈 메시, 애니메이션 | 구매 티어(Personal/Professional) 확인 필요 |
| `ThirdParty/MAEBeechForest` | MAE Beech Forest | Maelstrom Library | [Fab](https://www.fab.com/listings/e8f4e844-fc25-4f8a-80cd-6e03c6bff2f9) | 유료 (₩102,090~) | Fab 스탠다드 라이선스 | 불필요 | 2026-07-06 / 김기탁 | `L_Field_01` 숲·랜드스케이프 | 2.25GB, 텍스처가 용량 대부분 |
| `ThirdParty/GermanShepherd` | German Shepherd 3D Dog Model (추정) | RetroStyle Games (추정) | [Fab](https://www.fab.com/listings/5ffcabde-3356-4d75-b98e-580825f15e47) | 무료 | Fab 스탠다드 라이선스 | 불필요 | 2026-07-19 / SEUNGRAEM | 맹견 `BP_GuardDog` | 리스팅 설명(2,272 tris, 애니 8종)과 폴더 구성이 맞지만 **넣은 사람에게 출처 확인 필요** |
| `ThirdParty/BlockingStarterPack` | Blockout Starter Pack | Xavier Loux | [Fab](https://www.fab.com/listings/146d563e-5b57-4701-bbd5-c317ebfb18b5) | 유료 (₩21,860~) | Fab 스탠다드 라이선스 | 불필요 | 2026-07-24 / 김기탁 | 맵 7개 블록아웃 전부 (`MI_Dev*`, `SM_*`) | 데모는 이 팩으로 지어져 있다. 아트 패스에서 교체 예정 |
| `Fab/ArizonaRed` | Arizona Red (Gaillardia 'Arizona Red Shades') | HKhalife | [Fab](https://www.fab.com/listings/b09c61de-a3a6-426a-862c-adb78f646900) | 무료 | Fab 스탠다드 라이선스 | 불필요 | 2026-07-06 / 김기탁 | 꽃 퀘스트 `DA_Item_Flower`, `L_Field_01` | 리스팅에 "AI 사용 허용: 예" 표기 |
| `Fab/Rhododendron` | Rhododendron - Azalea (Free download) | Nestaeric | [Fab](https://www.fab.com/listings/869f66ab-8589-445d-89d7-dc22d5a26265) | 무료 | Fab 스탠다드 라이선스 | 불필요 | 2026-07-06 / 김기탁 | `DA_Item_Flower` 아이콘 텍스처 1장 | 스켈레탈 메시 본체는 미사용 |

### 에셋 외 외부 요소

| 항목 | 출처 | 조건 | 상태 |
|---|---|---|---|
| Unreal Engine 5.8 + 엔진 기본 콘텐츠(`/Engine`, 스타터 머티리얼 등) | Epic Games | Unreal Engine EULA (매출 $1M 초과분 5% 로열티 등) | 해당 없음(데모) |
| Wwise 2025.1.12 (`Plugins/Wwise*`, `Guest_WwiseProject`) | Audiokinetic | Audiokinetic 라이선스. 상용 배포 시 프로젝트 등록 필요, 소규모 프로젝트용 무료 티어 있음 | **프로젝트 등록 여부 확인 필요** |
| Wwise 사운드 원본(BGM, UI 효과음) | 미상 — `.wav` 원본이 리포지토리에 없음 | — | **gussen33(사운드 담당)에게 출처·라이선스 확인 필요** |
| 폰트 | 프로젝트 안에 커스텀 폰트 없음 (엔진 기본 Roboto) | Apache 2.0 (Roboto) | 해당 없음 |

### 확인 필요 목록 (사용자가 채울 것)

1. Fab 구매 계정과 티어 — Personal(최근 12개월 상업 매출 $100,000 미만)인지 Professional인지. 넥스트페스트 데모는 무료 배포라 Personal로 충분하지만, 계정은 하나로 통일해 두는 것이 좋다.
2. 맹견 팩의 정확한 출처 — SEUNGRAEM이 받은 리스팅 URL.
3. Wwise 사운드 원본 출처 — 직접 제작인지, 라이브러리(어디, 어떤 라이선스)인지.
4. Audiokinetic 프로젝트 등록 여부.

## 라이선스 종류와 할 일

| 라이선스 | 상업 사용 | 수정 | 게임에 포함해 배포 | 단독 재배포 | 크레딧 | 할 일 |
|---|---|---|---|---|---|---|
| Fab 스탠다드 라이선스 | 가능 | 가능 | 가능 | 불가 | 불필요 | 이 표에 기록. Personal/Professional 티어만 맞게 구매 |
| CC0 | 가능 | 가능 | 가능 | 가능 | 불필요 | 이 표에 기록 |
| CC BY 4.0 (Sketchfab 무료 모델 다수) | 가능 | 가능 | 가능 | 가능 | **필수** | 이 표 + 아래 「크레딧 표기」에 추가 |
| CC BY-NC | **불가** | 가능 | 비상업만 | — | 필수 | 상용 전 교체. 데모에도 넣지 말 것 |
| Quixel Megascans (Fab 내) | 가능(UE 프로젝트) | 가능 | 가능 | 불가 | 불필요 | 이 표에 기록. UE 외 엔진 사용 조건 다름 |
| 팩 자체 EULA (Gumroad·개인 스토어) | 팩마다 다름 | — | — | — | — | EULA 파일을 `Docs/Licenses/<팩이름>.txt`로 같이 커밋 |

- Fab 스탠다드 라이선스 요약은 법적 효력이 없고 EULA 본문이 기준이다: <https://www.fab.com/eula>. 요약: <https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab>
- "AI 사용 허용" 표기는 학습 사용 허용 여부지 우리 사용 조건과는 무관하다.

## 새 에셋을 넣을 때 체크리스트

1. 리스팅 페이지에서 **라이선스 조건**·제작자·가격을 확인하고 위 표에 한 줄 추가 (URL 포함).
2. 폴더는 `ThirdParty/` 또는 `Fab/`. 팩 안의 데모 맵·예제는 그대로 둬도 되지만 `MapsToCook`에 들어가지 않게 한다.
3. CC BY면 「크레딧 표기」에 문구 추가. CC BY-NC·개인용(Personal use only)이면 넣지 않는다.
4. 사운드·폰트·이미지도 같은 표에 적는다. 특히 사운드는 `.wav` 원본과 출처를 Wwise 프로젝트 옆 `Docs/Licenses/`에 남긴다.
5. 팀원이 넣는 경우 PR 본문에 출처 URL을 적게 하고, 리뷰에서 이 문서 갱신 여부를 본다.

## 크레딧 표기 (게임 내 크레딧·스토어 페이지용)

현재 크레딧 의무가 있는 에셋은 없다. CC BY 에셋이 들어오면 아래 형식으로 추가한다.

```
"<작품명>" by <제작자> (<URL>) — CC BY 4.0, <수정 여부>
```
