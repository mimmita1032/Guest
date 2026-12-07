// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GCameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Guest/Components/GPhotoSubjectComponent.h"
#include "Guest/Subsystem/GPhotoSubjectRegistrySubsystem.h"
#include "Guest/Components/CharacterComponents/GInventoryComponent.h"
#include "Guest/Items/Definition/GItemDefinition.h"
#include "Guest/Items/Fragments/GItemFragmentInventory.h"
#include "Guest/Items/Instance/GPhotoItemInstanceData.h"
#include "Guest/Subsystem/GQuestSubsystem.h"
#include "Guest/UI/Subsystems/GPhotoLibrarySubsystem.h"
#include "Guest/Utils/GLog.h"

namespace
{
	// 사진의 가로세로 비
	constexpr float GPhotoAspect = 16.0f / 9.0f;

	// 화면 전체 / 초점 틀에 쏘는 광선 격자
	constexpr int32 GFrameCols = 11;
	constexpr int32 GFrameRows = 7;
	constexpr int32 GFocusCols = 5;
	constexpr int32 GFocusRows = 5;

	// 박스 표면에 딱 붙은 벽이 수치 오차로 밖으로 판정되지 않게 주는 여유 (cm)
	constexpr float GBoxTolerance = 15.0f;

	// 같은 SubjectID를 가진 박스 묶음
	struct FSubjectGroup
	{
		FName SubjectID;
		FText DisplayName;
		float MinScreenCoverage = 1.0f;
		float GoodScreenCoverage = 0.01f;
		float ScoreWeight = 0.0f;
		TArray<FBox, TInlineAllocator<8>> Boxes;
		// SubjectID와 같은 태그가 붙은 액터도 이 피사체로 친다
		bool bTaggedActors = false;
		int32 FrameHits = 0;
		int32 FocusHits = 0;

		bool Contains(const FHitResult& Hit) const
		{
			if (bTaggedActors)
			{
				const AActor* HitActor = Hit.GetActor();
				if (HitActor && HitActor->ActorHasTag(SubjectID))
				{
					return true;
				}
			}

			for (const FBox& Box : Boxes)
			{
				if (Box.IsInsideOrOn(Hit.ImpactPoint))
				{
					return true;
				}
			}
			return false;
		}
	};
}

UGCameraComponent::UGCameraComponent()
{
	// 조준 중에만 돈다 (프레임에 잡힌 피사체 갱신). 평상시에는 꺼 둔다.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UGCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPendingShot();
	Super::EndPlay(EndPlayReason);
}

#pragma region Aim
void UGCameraComponent::BeginAim()
{
	if (bAiming) return;

	bAiming = true;
	AimZoomFactor = 1.0f;
	FramedSubjectTimer = 0.0f;
	SetComponentTickEnabled(true);

	OnAimChanged.Broadcast(true);
	OnAimZoomChanged.Broadcast(AimZoomFactor);
	RefreshFramedSubject();
}

void UGCameraComponent::EndAim()
{
	if (!bAiming) return;

	bAiming = false;
	SetComponentTickEnabled(false);

	if (!FramedSubjectID.IsNone() || !FramedNearMissID.IsNone())
	{
		FramedSubjectID = NAME_None;
		FramedNearMissID = NAME_None;
		FramedGrade = EPhotoGrade::None;
		OnFramedSubjectChanged.Broadcast(NAME_None, FText::GetEmpty(), EPhotoGrade::None);
	}
	OnAimChanged.Broadcast(false);
}

void UGCameraComponent::AdjustAimZoom(float Steps)
{
	if (!bAiming || FMath::IsNearlyZero(Steps)) return;

	const float NewFactor = FMath::Clamp(AimZoomFactor * FMath::Pow(AimZoomStepRatio, Steps), 1.0f, MaxAimZoom);
	if (FMath::IsNearlyEqual(NewFactor, AimZoomFactor)) return;

	AimZoomFactor = NewFactor;
	OnAimZoomChanged.Broadcast(AimZoomFactor);
}

float UGCameraComponent::GetAimFOV() const
{
	const float BaseTan = FMath::Tan(FMath::DegreesToRadians(AimBaseFOV * 0.5f));
	return FMath::RadiansToDegrees(2.0f * FMath::Atan(BaseTan / FMath::Max(AimZoomFactor, 1.0f)));
}

bool UGCameraComponent::CanShoot() const
{
	const UWorld* World = GetWorld();
	return bAiming && !bShotPending && World && (World->GetTimeSeconds() - LastShutterTime) >= ShutterCooldown;
}

void UGCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bAiming) return;

	FramedSubjectTimer -= DeltaTime;
	if (FramedSubjectTimer <= 0.0f)
	{
		FramedSubjectTimer = FramedSubjectInterval;
		RefreshFramedSubject();
	}
}

void UGCameraComponent::RefreshFramedSubject()
{
	const FPhotoFrameResult Result = EvaluateFrame();
	if (Result.SubjectID == FramedSubjectID && Result.Grade == FramedGrade && Result.NearMissSubjectID == FramedNearMissID) return;

	FramedSubjectID = Result.SubjectID;
	FramedGrade = Result.Grade;
	FramedNearMissID = Result.NearMissSubjectID;
	OnFramedSubjectChanged.Broadcast(Result.SubjectID,
		Result.SubjectID.IsNone() ? Result.NearMissName : Result.DisplayName, Result.Grade);
}

FText UGCameraComponent::FindSubjectDisplayName(FName SubjectID) const
{
	if (SubjectID.IsNone()) return FText::GetEmpty();

	const UWorld* World = GetWorld();
	UGPhotoSubjectRegistrySubsystem* Registry = World ? World->GetSubsystem<UGPhotoSubjectRegistrySubsystem>() : nullptr;
	if (!Registry) return FText::GetEmpty();

	TArray<UGPhotoSubjectComponent*> Subjects;
	Registry->GetSubjects(Subjects);
	for (const UGPhotoSubjectComponent* Subject : Subjects)
	{
		if (Subject && Subject->SubjectID == SubjectID && !Subject->DisplayName.IsEmpty())
		{
			return Subject->DisplayName;
		}
	}
	return FText::GetEmpty();
}

void UGCameraComponent::FinishShutter(EPhotoShutterResult Result, const FPhotoData& Photo)
{
	if (const UWorld* World = GetWorld())
	{
		LastShutterTime = World->GetTimeSeconds();
	}
	OnShutterResult.Broadcast(Result, Photo.SubjectID, Photo.SubjectName, Photo.Grade);
}
#pragma endregion

#pragma region Judgment
bool UGCameraComponent::GetShotView(FVector& OutLocation, FRotator& OutRotation, float& OutHalfTanX, float& OutHalfTanY) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager)
	{
		return false;
	}

	OutLocation = PC->PlayerCameraManager->GetCameraLocation();
	OutRotation = PC->PlayerCameraManager->GetCameraRotation();

	// 화각은 16:9 화면의 가로 기준이다. 세로는 거기서 정해지고, 화면이 16:9보다 좁으면
	// 가로가 그만큼 잘려 보인다 (에디터 뷰포트가 그렇다). 사진은 화면 가운데를 16:9로
	// 잘라 남기므로, 좁은 화면에서는 사진의 화각도 같이 좁아진다.
	const float NominalTanX = FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager->GetFOVAngle() * 0.5f));

	float ViewAspect = GPhotoAspect;
	if (const UWorld* World = GetWorld())
	{
		if (const UGameViewportClient* ViewportClient = World->GetGameViewport())
		{
			if (ViewportClient->Viewport)
			{
				const FIntPoint Size = ViewportClient->Viewport->GetSizeXY();
				if (Size.X > 0 && Size.Y > 0)
				{
					ViewAspect = static_cast<float>(Size.X) / static_cast<float>(Size.Y);
				}
			}
		}
	}

	OutHalfTanX = NominalTanX * FMath::Min(1.0f, ViewAspect / GPhotoAspect);
	OutHalfTanY = OutHalfTanX / GPhotoAspect;
	return OutHalfTanX > KINDA_SMALL_NUMBER;
}

FPhotoFrameResult UGCameraComponent::EvaluateFrame() const
{
	FPhotoFrameResult Result;

	const UWorld* World = GetWorld();
	UGPhotoSubjectRegistrySubsystem* Registry = World ? World->GetSubsystem<UGPhotoSubjectRegistrySubsystem>() : nullptr;
	if (!Registry)
	{
		return Result;
	}

	TArray<UGPhotoSubjectComponent*> Subjects;
	Registry->GetSubjects(Subjects);
	if (Subjects.IsEmpty())
	{
		return Result;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	float HalfTanX = 0.0f, HalfTanY = 0.0f;
	if (!GetShotView(ViewLocation, ViewRotation, HalfTanX, HalfTanY))
	{
		return Result;
	}

	// 같은 SubjectID끼리 묶는다. 기준값은 묶음 안에서 가장 너그러운 것을 쓴다 —
	// 박스를 여러 개로 나눈 것은 판정을 까다롭게 하려는 게 아니라 모양을 맞추려는 것이다.
	TArray<FSubjectGroup, TInlineAllocator<8>> Groups;
	for (const UGPhotoSubjectComponent* Subject : Subjects)
	{
		if (!Subject || Subject->SubjectID.IsNone())
		{
			continue;
		}

		FSubjectGroup* Group = Groups.FindByPredicate([Subject](const FSubjectGroup& G) { return G.SubjectID == Subject->SubjectID; });
		if (!Group)
		{
			Group = &Groups.AddDefaulted_GetRef();
			Group->SubjectID = Subject->SubjectID;
		}

		if (Subject->bUseTaggedActors)
		{
			Group->bTaggedActors = true;
		}
		else
		{
			FVector Center, Extent;
			Subject->GetWorldBox(Center, Extent);
			Group->Boxes.Add(FBox::BuildAABB(Center, Extent + FVector(GBoxTolerance)));
		}

		if (Group->DisplayName.IsEmpty())
		{
			Group->DisplayName = Subject->DisplayName;
		}
		Group->MinScreenCoverage  = FMath::Min(Group->MinScreenCoverage, Subject->MinScreenCoverage);
		Group->GoodScreenCoverage = FMath::Max(Group->GoodScreenCoverage, Subject->GoodScreenCoverage);
		Group->ScoreWeight        = FMath::Max(Group->ScoreWeight, Subject->ScoreWeight);
	}
	if (Groups.IsEmpty())
	{
		return Result;
	}

	const FRotationMatrix ViewMatrix(ViewRotation);
	const FVector Forward = ViewMatrix.GetScaledAxis(EAxis::X);
	const FVector Right   = ViewMatrix.GetScaledAxis(EAxis::Y);
	const FVector Up      = ViewMatrix.GetScaledAxis(EAxis::Z);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GPhotoFrameJudge), /*bTraceComplex=*/false);
	Params.AddIgnoredActor(GetOwner());

	// 화면의 한 점(-1~1)으로 광선을 쏴, 처음 닿은 지점이 들어 있는 묶음의 표를 올린다
	auto Sample = [&](float NdcX, float NdcY, bool bFocus)
	{
		const FVector Dir = (Forward + Right * (NdcX * HalfTanX) + Up * (NdcY * HalfTanY)).GetSafeNormal();

		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + Dir * MaxJudgeDistance, ECC_Visibility, Params))
		{
			return; // 하늘
		}

		for (FSubjectGroup& Group : Groups)
		{
			if (Group.Contains(Hit))
			{
				++(bFocus ? Group.FocusHits : Group.FrameHits);
			}
		}
	};

	for (int32 Row = 0; Row < GFrameRows; ++Row)
	{
		for (int32 Col = 0; Col < GFrameCols; ++Col)
		{
			Sample(-1.0f + (2.0f * Col + 1.0f) / GFrameCols, -1.0f + (2.0f * Row + 1.0f) / GFrameRows, false);
		}
	}
	for (int32 Row = 0; Row < GFocusRows; ++Row)
	{
		for (int32 Col = 0; Col < GFocusCols; ++Col)
		{
			Sample(
				static_cast<float>(FocusHalfExtent.X) * (-1.0f + (2.0f * Col + 1.0f) / GFocusCols),
				static_cast<float>(FocusHalfExtent.Y) * (-1.0f + (2.0f * Row + 1.0f) / GFocusRows),
				true);
		}
	}

	float BestScore = 0.0f;
	float BestNearMissFrame = 0.0f;
	for (const FSubjectGroup& Group : Groups)
	{
		const float FrameRatio = static_cast<float>(Group.FrameHits) / (GFrameCols * GFrameRows);
		const float FocusRatio = static_cast<float>(Group.FocusHits) / (GFocusCols * GFocusRows);

		// 너무 작게 담긴 것은 "찍는 중"이 아니다
		if (FrameRatio < Group.MinScreenCoverage)
		{
			continue;
		}

		// 초점 틀에 들어와 있어야 한다. 다만 화면을 넉넉히 채웠다면 초점이 비껴 있어도 인정한다 —
		// 골목 계단을 가운데 두고 양옆으로 집들을 담은 사진은 누가 봐도 마을 사진이다.
		if (FocusRatio < MinFocusRatio && FrameRatio < Group.GoodScreenCoverage)
		{
			// 보이긴 하는데 초점에서 벗어나 있다 — 안내용으로 가장 크게 걸친 것을 기억해 둔다
			if (FrameRatio > BestNearMissFrame)
			{
				BestNearMissFrame = FrameRatio;
				Result.NearMissSubjectID = Group.SubjectID;
				Result.NearMissName = Group.DisplayName;
			}
			continue;
		}

		// 초점 틀을 얼마나 채웠는가 반, 화면에 얼마나 크게 담겼는가 반
		const float SizeScore = FMath::Clamp(FrameRatio / Group.GoodScreenCoverage, 0.0f, 1.0f);
		const float Quality = 0.5f * FocusRatio + 0.5f * SizeScore;
		const float Score = Quality * Group.ScoreWeight;
		if (Score <= BestScore)
		{
			continue;
		}

		BestScore = Score;
		Result.SubjectID   = Group.SubjectID;
		Result.DisplayName = Group.DisplayName;
		Result.FrameRatio  = FrameRatio;
		Result.FocusRatio  = FocusRatio;
		Result.Quality     = Quality;
		Result.Grade       = Quality >= GreatQuality ? EPhotoGrade::Great
			: (Quality >= GoodQuality ? EPhotoGrade::Good : EPhotoGrade::Rough);
	}

	if (!Result.SubjectID.IsNone())
	{
		Result.NearMissSubjectID = NAME_None;
		Result.NearMissName = FText::GetEmpty();
	}

	return Result;
}

void UGCameraComponent::ResolveShot(FName PlaceSubjectID, FPhotoData& InOutPhoto) const
{
	InOutPhoto.SubjectID = NAME_None;
	InOutPhoto.SubjectName = FText::GetEmpty();
	InOutPhoto.Grade = EPhotoGrade::None;

	if (SubjectResolution != EPhotoSubjectResolution::PlaceOnly)
	{
		const FPhotoFrameResult Frame = EvaluateFrame();
		if (!Frame.SubjectID.IsNone())
		{
			InOutPhoto.SubjectID = Frame.SubjectID;
			InOutPhoto.SubjectName = Frame.DisplayName;
			InOutPhoto.Grade = Frame.Grade;

			G_LOG(TEXT("피사체 판정: %s (화면 %.1f%%, 초점 %.0f%%, 품질 %.2f, 등급 %d)"),
				*Frame.SubjectID.ToString(), Frame.FrameRatio * 100.0f, Frame.FocusRatio * 100.0f,
				Frame.Quality, static_cast<int32>(Frame.Grade));
			return;
		}

		if (SubjectResolution == EPhotoSubjectResolution::FrameOnly)
		{
			return;
		}
	}

	// 장소 판정 — 구도를 잴 수 없으므로 통과 등급으로 둔다
	if (!PlaceSubjectID.IsNone())
	{
		InOutPhoto.SubjectID = PlaceSubjectID;
		InOutPhoto.SubjectName = FindSubjectDisplayName(PlaceSubjectID);
		InOutPhoto.Grade = EPhotoGrade::Good;
	}
}
#pragma endregion

#pragma region Shutter
bool UGCameraComponent::TakePhoto(const FPhotoData& Metadata)
{
	UWorld* World = GetWorld();
	if (!World || bShotPending)
	{
		return false;
	}

	if (!PhotoItemDefinition)
	{
		G_WARN(TEXT("카메라: PhotoItemDefinition 미설정 — 사진을 아이템으로 만들 수 없습니다."));
		FinishShutter(EPhotoShutterResult::Failed, Metadata);
		return false;
	}

	UGInventoryComponent* InvComp = GetOwner() ? GetOwner()->FindComponentByClass<UGInventoryComponent>() : nullptr;
	if (!InvComp)
	{
		G_WARN(TEXT("카메라: 오너에 인벤토리 컴포넌트가 없습니다."));
		FinishShutter(EPhotoShutterResult::Failed, Metadata);
		return false;
	}

	// 아무것도 담기지 않은 사진은 가방 칸만 차지한다. 남기지 않고 그렇다고 알려준다.
	if (Metadata.SubjectID.IsNone() && !bKeepSubjectlessPhotos)
	{
		FinishShutter(EPhotoShutterResult::NoSubject, Metadata);
		return false;
	}

	// 픽셀 읽기·PNG 압축은 무거우므로 인벤토리 공간부터 확인하고 시작한다
	FIntPoint ItemSize(1, 1);
	if (const UGItemFragmentInventory* InvFrag = PhotoItemDefinition->FindFragmentByClass<UGItemFragmentInventory>())
	{
		ItemSize = InvFrag->GridSize;
	}
	if (!InvComp->HasSpaceForItem(ItemSize))
	{
		G_WARN(TEXT("카메라: 인벤토리에 공간이 없어 촬영을 취소합니다. (필요 %dx%d)"), ItemSize.X, ItemSize.Y);
		FinishShutter(EPhotoShutterResult::NoSpace, Metadata);
		return false;
	}

	// 플레이어가 보고 있는 화면을 UI 없이 읽어 달라고 엔진에 청한다. 엔진은 다음 프레임에
	// 씬을 그린 직후(UI를 올리기 전)에 읽어서 델리게이트로 돌려준다.
	bShotPending = true;
	PendingPhoto = Metadata;
	LastShutterTime = World->GetTimeSeconds();

	ScreenshotHandle = UGameViewportClient::OnScreenshotCaptured().AddUObject(this, &UGCameraComponent::HandleScreenshotCaptured);
	FScreenshotRequest::RequestScreenshot(/*bInShowUI=*/false);

	// 창이 가려졌거나 뷰포트가 없으면 영영 오지 않을 수 있다 — 그대로 두면 다시는 못 찍는다
	World->GetTimerManager().SetTimer(ScreenshotTimeoutTimer, this, &UGCameraComponent::HandleScreenshotTimeout, 1.0f, false);
	return true;
}

void UGCameraComponent::ClearPendingShot()
{
	if (ScreenshotHandle.IsValid())
	{
		UGameViewportClient::OnScreenshotCaptured().Remove(ScreenshotHandle);
		ScreenshotHandle.Reset();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ScreenshotTimeoutTimer);
	}
	bShotPending = false;
}

void UGCameraComponent::HandleScreenshotTimeout()
{
	if (!bShotPending) return;

	G_WARN(TEXT("카메라: 화면을 읽지 못했습니다 (응답 없음)."));
	const FPhotoData Photo = PendingPhoto;
	ClearPendingShot();
	FinishShutter(EPhotoShutterResult::Failed, Photo);
}

void UGCameraComponent::HandleScreenshotCaptured(int32 Width, int32 Height, const TArray<FColor>& Bitmap)
{
	if (!bShotPending) return;

	FPhotoData NewPhoto = PendingPhoto;
	ClearPendingShot();

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UGInventoryComponent* InvComp = GetOwner() ? GetOwner()->FindComponentByClass<UGInventoryComponent>() : nullptr;
	if (!GI || !InvComp || Width <= 0 || Height <= 0 || Bitmap.Num() < Width * Height)
	{
		G_WARN(TEXT("카메라: 화면 읽기 실패 (%dx%d, %d픽셀)"), Width, Height, Bitmap.Num());
		FinishShutter(EPhotoShutterResult::Failed, NewPhoto);
		return;
	}

	// 화면 가운데를 16:9로 잘라낸다 (창 비율이 어떻든 사진은 같은 모양이다)
	int32 CropW = Width;
	int32 CropH = FMath::RoundToInt32(Width / GPhotoAspect);
	if (CropH > Height)
	{
		CropH = Height;
		CropW = FMath::RoundToInt32(Height * GPhotoAspect);
	}
	CropW = FMath::Clamp(CropW, 1, Width);
	CropH = FMath::Clamp(CropH, 1, Height);
	const int32 OffsetX = (Width - CropW) / 2;
	const int32 OffsetY = (Height - CropH) / 2;

	TArray<FColor> Cropped;
	Cropped.SetNumUninitialized(CropW * CropH);
	for (int32 Y = 0; Y < CropH; ++Y)
	{
		FMemory::Memcpy(&Cropped[Y * CropW], &Bitmap[(Y + OffsetY) * Width + OffsetX], CropW * sizeof(FColor));
	}

	const int32 OutW = FMath::Max(PhotoResolution.X, 16);
	const int32 OutH = FMath::Max(PhotoResolution.Y, 9);
	TArray<FColor> Pixels;
	if (CropW == OutW && CropH == OutH)
	{
		Pixels = MoveTemp(Cropped);
	}
	else
	{
		Pixels.SetNumUninitialized(OutW * OutH);
		FImageUtils::ImageResize(CropW, CropH, Cropped, OutW, OutH, Pixels, /*bLinearSpace=*/false);
	}

	// 화면 버퍼의 알파는 믿을 수 없다 → UImage가 투명하게 그리지 않도록 불투명으로 고정
	for (FColor& Pixel : Pixels)
	{
		Pixel.A = 255;
	}

	UTexture2D* Snapshot = UTexture2D::CreateTransient(OutW, OutH, PF_B8G8R8A8);
	if (!Snapshot)
	{
		G_WARN(TEXT("카메라: 스냅샷 텍스처 생성 실패"));
		FinishShutter(EPhotoShutterResult::Failed, NewPhoto);
		return;
	}

	// Outer를 GameInstance로 변경 → 레벨 전환 후에도 GC되지 않음
	Snapshot->Rename(nullptr, GI, REN_DontCreateRedirectors);

	void* TexData = Snapshot->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(TexData, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Snapshot->GetPlatformData()->Mips[0].BulkData.Unlock();
	Snapshot->UpdateResource();

	NewPhoto.Snapshot      = Snapshot;
	NewPhoto.RealWorldTime = FDateTime::Now();

	// 세이브 파일에 사진을 남기기 위해 촬영 시점에 PNG로 압축해 보관 (텍스처는 직렬화 불가)
	TArray64<uint8> PngData;
	FImageUtils::PNGCompressImageArray(OutW, OutH,
		TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), PngData);
	NewPhoto.CompressedImage.Reset();
	NewPhoto.CompressedImage.Append(PngData.GetData(), static_cast<int32>(PngData.Num()));

	// 사진의 저장소는 인벤토리 하나뿐이다 — 갤러리는 이걸 읽어 보여주는 뷰일 뿐
	FGPhotoItemInstanceData PhotoInstanceData;
	PhotoInstanceData.PhotoData = NewPhoto;

	const FInventoryItemHandle Handle =
		InvComp->GrantItemWithData(PhotoItemDefinition, FInstancedStruct::Make(PhotoInstanceData));

	if (!Handle.IsValid())
	{
		// 셔터를 누를 때 공간을 확인했으므로, 그 한 프레임 사이에 가방이 찬 경우뿐이다
		G_WARN(TEXT("카메라: 사진 아이템 지급 실패"));
		FinishShutter(EPhotoShutterResult::NoSpace, NewPhoto);
		return;
	}

	// 갤러리 실시간 갱신용 — 인벤토리를 다시 훑지 않고 방금 찍은 것만 밀어넣는다
	if (UGPhotoLibrarySubsystem* PhotoLib = GI->GetSubsystem<UGPhotoLibrarySubsystem>())
	{
		PhotoLib->NotifyPhotoTaken(NewPhoto);
	}

	// 알아볼 만하게 담긴 사진만 의뢰를 진행시킨다
	if (!NewPhoto.SubjectID.IsNone() && NewPhoto.Grade >= EPhotoGrade::Good)
	{
		UGQuestSubsystem::ReportObjective(this, NewPhoto.SubjectID);
	}

	OnPhotoTaken.Broadcast(NewPhoto);
	FinishShutter(EPhotoShutterResult::Success, NewPhoto);
	G_LOG(TEXT("사진 촬영 완료: %d년 %s (피사체 %s, 등급 %d)"), NewPhoto.InGameYear, *NewPhoto.PlaceName.ToString(),
		*NewPhoto.SubjectID.ToString(), static_cast<int32>(NewPhoto.Grade));
}
#pragma endregion
