// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Guest/Data/DataAssets/GSpacetimeTypes.h"
#include "GCameraComponent.generated.h"

class UGItemDefinition;
class UGPhotoSubjectComponent;

// 사진의 SubjectID를 무엇으로 채울지.
UENUM(BlueprintType)
enum class EPhotoSubjectResolution : uint8
{
	// 프레임 판정을 먼저 하고, 잡히는 피사체가 없으면 촬영 좌표의 PhotoSubjectID로 떨어진다.
	// 피사체 컴포넌트를 아직 배치하지 않은 레벨에서도 기존 퀘스트가 그대로 돌아간다.
	FrameThenPlace	UMETA(DisplayName = "프레임 우선, 없으면 장소"),

	// 프레임 판정만 쓴다. 기준 미달이면 사진에 SubjectID가 남지 않는다.
	// 모든 레벨에 피사체 컴포넌트를 배치한 뒤 여기로 옮긴다.
	FrameOnly		UMETA(DisplayName = "프레임만"),

	// 예전 방식 — 촬영 좌표의 PhotoSubjectID를 그대로 쓴다. 문제 추적용 비상구.
	PlaceOnly		UMETA(DisplayName = "장소만")
};

// 셔터를 눌렀을 때의 결과. 화면에 무엇을 띄울지 UI가 이것으로 고른다.
UENUM(BlueprintType)
enum class EPhotoShutterResult : uint8
{
	Success,
	// 화면에 피사체가 없어서 남기지 않았다 (bKeepSubjectlessPhotos가 꺼져 있을 때)
	NoSubject,
	// 인벤토리에 사진 한 장 들어갈 자리가 없다
	NoSpace,
	// 설정 누락·픽셀 읽기 실패 등 플레이어가 어쩔 수 없는 실패
	Failed
};

// 지금 화면을 판정한 결과.
USTRUCT(BlueprintType)
struct FPhotoFrameResult
{
	GENERATED_BODY()

	// 잡힌 피사체 (없으면 None)
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FName SubjectID;

	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	EPhotoGrade Grade = EPhotoGrade::None;

	// 화면 전체에서 피사체가 실제로 보이는 비율 (0~1)
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	float FrameRatio = 0.0f;

	// 초점 틀 안에서 피사체가 보이는 비율 (0~1)
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	float FocusRatio = 0.0f;

	// 크기와 초점을 합친 품질 (0~1). 등급은 이 값으로 매긴다
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	float Quality = 0.0f;

	// 인식된 피사체는 없지만 화면에 걸쳐 있는 것 (없으면 None).
	// "저게 보이긴 하는데 왜 안 잡히지"에 답하기 위한 값이다 — 초점 틀에 넣으라고 안내할 때 쓴다.
	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FName NearMissSubjectID;

	UPROPERTY(BlueprintReadOnly, Category = "Photo")
	FText NearMissName;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPhotoAimChanged, bool, bAiming);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPhotoZoomChanged, float, ZoomFactor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFramedSubjectChanged, FName, SubjectID, const FText&, DisplayName, EPhotoGrade, Grade);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnPhotoShutterResult, EPhotoShutterResult, Result, FName, SubjectID, const FText&, SubjectName, EPhotoGrade, Grade);

/**
 * UGCameraComponent
 *
 * 디지캠의 "찍는" 쪽. 세 가지를 한다.
 *  - 촬영 자세(Aim): 카메라를 눈에 댄 상태와 줌 배율을 쥔다. 시점 전환은 오너(캐릭터)가 한다.
 *  - 판정(EvaluateFrame): 지금 화면에 무엇이 얼마나 잘 담겼는지.
 *  - 촬영(TakePhoto): 플레이어가 보고 있는 화면을 그대로 사진으로 남긴다.
 *
 * 사진은 별도 캡처로 다시 그리지 않고 화면 자체를 읽는다 — 노출·그림자·후처리가
 * 눈으로 본 것과 한 치도 다르지 않아야 "본 대로 찍힌다"가 성립하기 때문이다.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class GUEST_API UGCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGCameraComponent();

	// 촬영 → 인벤토리에 사진 아이템 지급.
	// 화면은 다음 프레임에 읽히므로 결과는 OnShutterResult / OnPhotoTaken으로 온다.
	// 반환값은 "촬영이 시작됐는가"다 (공간 부족·피사체 없음 등으로 거절되면 false).
	UFUNCTION(BlueprintCallable, Category = "Camera")
	bool TakePhoto(const FPhotoData& Metadata);

	// 사진이 인벤토리에 들어간 직후
	UPROPERTY(BlueprintAssignable, Category = "Camera")
	FOnPhotoTaken OnPhotoTaken;

#pragma region Aim
	// ── 촬영 자세(뷰파인더 모드) ──────────────────────────────────────────────
	// 카메라를 눈에 대고 있는 상태다. 이 동안 화면이 곧 사진이 된다 — 시점 전환·줌·조준은
	// 오너(캐릭터)가 IsAiming / GetAimFOV를 읽어 처리하고, 이 컴포넌트는 상태와 판정만 쥔다.

	UFUNCTION(BlueprintCallable, Category = "Camera|Aim")
	void BeginAim();

	UFUNCTION(BlueprintCallable, Category = "Camera|Aim")
	void EndAim();

	UFUNCTION(BlueprintPure, Category = "Camera|Aim")
	bool IsAiming() const { return bAiming; }

	// 휠 한 칸 = Steps 1. 양수면 당긴다.
	UFUNCTION(BlueprintCallable, Category = "Camera|Aim")
	void AdjustAimZoom(float Steps);

	UFUNCTION(BlueprintPure, Category = "Camera|Aim")
	float GetAimZoomFactor() const { return AimZoomFactor; }

	// 지금 줌 배율에 해당하는 수평 화각. 배율은 초점거리 비율이라 화각과 선형이 아니다.
	UFUNCTION(BlueprintPure, Category = "Camera|Aim")
	float GetAimFOV() const;

	// 방금 찍었으면 잠깐 다시 못 찍는다 — 연타로 같은 사진이 인벤토리를 채우는 것을 막는다.
	UFUNCTION(BlueprintPure, Category = "Camera|Aim")
	bool CanShoot() const;

	// 지금 프레임에 잡혀 있는 피사체 (없으면 None). 조준 중에만 갱신된다.
	UFUNCTION(BlueprintPure, Category = "Camera|Aim")
	FName GetFramedSubjectID() const { return FramedSubjectID; }

	UPROPERTY(BlueprintAssignable, Category = "Camera|Aim")
	FOnPhotoAimChanged OnAimChanged;

	UPROPERTY(BlueprintAssignable, Category = "Camera|Aim")
	FOnPhotoZoomChanged OnAimZoomChanged;

	// 조준 중 프레임에 잡힌 피사체나 그 등급이 바뀔 때. 셔터를 누르기 전에 "이게 이만큼 찍힌다"를 알려준다.
	// SubjectID가 None인데 DisplayName이 있으면 "화면에 걸쳐 있지만 아직 안 잡힌 것"의 이름이다.
	UPROPERTY(BlueprintAssignable, Category = "Camera|Aim")
	FOnFramedSubjectChanged OnFramedSubjectChanged;

	// 셔터를 누를 때마다 성공·실패를 가리지 않고 한 번 나간다.
	UPROPERTY(BlueprintAssignable, Category = "Camera|Aim")
	FOnPhotoShutterResult OnShutterResult;
#pragma endregion

#pragma region Judgment
	// 지금 화면에 담긴 것 중 "무엇을 얼마나 잘 찍는 중인가"를 판정한다.
	//
	// 화면에 격자로 광선을 쏴서, 광선이 처음 닿은 지점이 피사체 박스 안이면(또는 닿은 액터에
	// 피사체 태그가 붙어 있으면) 그 칸에 피사체가 "보인다"고 센다. 박스를 화면에 투영해 넓이를 재던 예전 방식은 박스 안의 빈 하늘과 바닥,
	// 앞을 가린 벽까지 전부 피사체로 쳤다 — 그래서 마을 쪽 바닥만 찍어도 마을로 인식됐다.
	// 닿은 지점으로 세면 가림 검사가 따로 필요 없고, 박스 안에 서서 찍는 것도 자연히 된다.
	//
	// 인식 조건은 둘이다: 화면 전체에서 최소 넓이를 넘을 것, 초점 틀 안에 충분히 들어와 있을 것
	// (화면을 GoodScreenCoverage만큼 채웠으면 초점이 비껴 있어도 인정한다).
	// 같은 SubjectID를 가진 박스는 하나의 피사체로 합쳐 센다 (마을을 집 여러 채로 나눠 표시할 수 있다).
	UFUNCTION(BlueprintCallable, Category = "Camera|Photo")
	FPhotoFrameResult EvaluateFrame() const;

	// 사진에 기록할 피사체·이름·등급을 채운다.
	// PlaceSubjectID는 촬영 좌표의 FSpacetimeData::PhotoSubjectID —
	// 어느 쪽을 쓸지는 SubjectResolution이 정하므로 호출부는 모드를 몰라도 된다.
	void ResolveShot(FName PlaceSubjectID, FPhotoData& InOutPhoto) const;
#pragma endregion

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 줌 1배일 때의 수평 화각. 평상시 시야(90~100)보다 좁혀야 "카메라를 들었다"는 느낌이 난다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "10.0", ClampMax = "120.0"))
	float AimBaseFOV = 70.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "1.0"))
	float MaxAimZoom = 4.0f;

	// 휠 한 칸에 배율을 몇 배로 만들지. 곱으로 올려야 어느 배율에서든 한 칸의 체감이 같다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "1.01"))
	float AimZoomStepRatio = 1.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "0.0"))
	float ShutterCooldown = 0.6f;

	// 조준 중 피사체를 다시 판정하는 간격(초). 판정 한 번에 광선이 100발쯤 나간다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Aim", meta = (ClampMin = "0.05"))
	float FramedSubjectInterval = 0.2f;

	// 사진의 SubjectID를 무엇으로 채울지. 기본값은 기존 콘텐츠를 깨지 않는 FrameThenPlace다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera|Photo")
	EPhotoSubjectResolution SubjectResolution = EPhotoSubjectResolution::FrameThenPlace;

	// 초점 틀의 반크기 (화면 중앙 기준, 화면 반폭·반높이에 대한 비율).
	// HUD의 초점 틀 그림(1920×1080에서 256×192)과 맞춰 둔 값이다 — 그림을 바꾸면 같이 바꾼다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Judgment")
	FVector2D FocusHalfExtent = FVector2D(0.14, 0.18);

	// 초점 틀 안 표본 중 이만큼은 피사체에 닿아야 인식한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Judgment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinFocusRatio = 0.3f;

	// 품질이 이 값 이상이면 Good / Great. 의뢰는 Good부터 진행된다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Judgment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GoodQuality = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Judgment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GreatQuality = 0.8f;

	// 이보다 먼 것은 판정하지 않는다 (cm)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Judgment", meta = (ClampMin = "1000.0"))
	float MaxJudgeDistance = 200000.0f;

	// 피사체가 없는 사진도 인벤토리에 남길지.
	// 꺼 두면 "아무것도 담기지 않았다"만 띄우고 가방 칸을 쓰지 않는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Camera|Photo")
	bool bKeepSubjectlessPhotos = false;

	// 저장할 사진 크기. 화면을 16:9로 잘라 이 크기로 줄인다 — 세이브 파일에 PNG로 들어가므로 작을수록 가볍다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Photo")
	FIntPoint PhotoResolution = FIntPoint(1280, 720);

	// 모든 사진이 공유하는 설계도 (에디터에서 DA_Item_Photo 지정)
	// 개체마다 다른 내용은 FGPhotoItemInstanceData로 들어간다
	UPROPERTY(EditDefaultsOnly, Category = "Camera|Photo")
	TObjectPtr<const UGItemDefinition> PhotoItemDefinition;

private:
	// 플레이어가 지금 보고 있는 시점. 사진으로 잘려 남는 16:9 영역 기준의 반화각 탄젠트를 돌려준다.
	bool GetShotView(FVector& OutLocation, FRotator& OutRotation, float& OutHalfTanX, float& OutHalfTanY) const;

	// SubjectID에 해당하는 표시 이름 (등록된 피사체에서 찾는다. 없으면 빈 텍스트)
	FText FindSubjectDisplayName(FName SubjectID) const;

	void RefreshFramedSubject();
	void FinishShutter(EPhotoShutterResult Result, const FPhotoData& Photo);

	// 화면 읽기가 끝났을 때 (UGameViewportClient::OnScreenshotCaptured)
	void HandleScreenshotCaptured(int32 Width, int32 Height, const TArray<FColor>& Bitmap);
	void HandleScreenshotTimeout();
	void ClearPendingShot();

	bool bAiming = false;
	float AimZoomFactor = 1.0f;
	float FramedSubjectTimer = 0.0f;
	FName FramedSubjectID;
	EPhotoGrade FramedGrade = EPhotoGrade::None;
	FName FramedNearMissID;
	double LastShutterTime = -1000.0;

	// 셔터를 누르고 화면이 읽히기를 기다리는 동안의 사진
	bool bShotPending = false;
	FPhotoData PendingPhoto;
	FDelegateHandle ScreenshotHandle;
	FTimerHandle ScreenshotTimeoutTimer;
};
