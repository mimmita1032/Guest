// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "GInteractionComponent.h"
#include "Engine/OverlapResult.h"
#include "Guest/Components/Interaction/GInteractionComponent.h"
#include "Guest/Interfaces/GInteractableInterface.h"
#include "Guest/Utils/GLog.h"
#include "GameFramework/Character.h"
#include "DrawDebugHelpers.h"

UGInteractionComponent::UGInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* NewFocusedActor = FindInteractable();

	if (FocusedActor != NewFocusedActor)
	{
		if (FocusedActor)
		{
			TArray<UPrimitiveComponent*> VisualComps;
			FocusedActor->GetComponents<UPrimitiveComponent>(VisualComps);
			for (UPrimitiveComponent* Comp : VisualComps)
			{
				Comp->SetRenderCustomDepth(false);
			}
		}

		FocusedActor = NewFocusedActor;

		if (FocusedActor)
		{
			TArray<UPrimitiveComponent*> VisualComps;
			FocusedActor->GetComponents<UPrimitiveComponent>(VisualComps);
			for (UPrimitiveComponent* Comp : VisualComps)
			{
				Comp->SetCustomDepthStencilValue(250);
				Comp->SetRenderCustomDepth(true);
			}

			if (FocusedActor->GetClass()->ImplementsInterface(UGInteractableInterface::StaticClass()))
			{
				CurrentInteractText = IGInteractableInterface::Execute_GetInteractText(FocusedActor);
				OnInteractTextChanged.Broadcast(CurrentInteractText);
			}
		}
		else
		{

			CurrentInteractText = FText::GetEmpty();
			OnInteractTextChanged.Broadcast(CurrentInteractText);
		}
	}
}

#if ENABLE_DRAW_DEBUG
static TAutoConsoleVariable<int32> CVarGuestDebugInteraction(
	TEXT("guest.Debug.Interaction"), 0,
	TEXT("1이면 상호작용 판정 라인을 화면에 그린다"), ECVF_Cheat);
#endif

AActor* UGInteractionComponent::FindInteractable() const
{
	// 소유자 확인 및 시선 기준 시작점 설정
	AActor* Owner = GetOwner();
	if (!Owner) return nullptr;
	if (!GetWorld()) return nullptr;

	FVector Start;
	FRotator Rotation;
	Owner->GetActorEyesViewPoint(Start, Rotation);
	FVector End = Start + (Rotation.Vector() * InteractionRange);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Owner); // 본인 제외

	// 라인 트레이스 실행 (Visibility 채널 사용)
	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params);

#if ENABLE_DRAW_DEBUG
	// 디버그 라인 (히트: 초록, 실패: 빨강). 기본은 꺼져 있다 — 콘솔에서 guest.Debug.Interaction 1
	if (CVarGuestDebugInteraction.GetValueOnGameThread())
	{
		const FColor DebugColor = bHit ? FColor::Green : FColor::Red;
		DrawDebugLine(GetWorld(), Start, End, DebugColor, false, 0.1f, 0, 1.0f);
	}
#endif

	if (bHit)
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor)
		{
			// 인터페이스 구현 여부 확인
			if (HitActor->GetClass()->ImplementsInterface(UGInteractableInterface::StaticClass()))
			{
				return HitActor;
			}
		}
	}

	// 시선에 걸린 것이 없으면 발 앞 가까이에 있는 것을 찾는다.
	// 시선은 아래로 일정 각도까지만 내려가서, 바닥에 놓인 낮은 물건에는 직선이 닿지 않는다
	TArray<FOverlapResult> Overlaps;
	const FVector Center = Owner->GetActorLocation();
	GetWorld()->OverlapMultiByChannel(Overlaps, Center, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(NearbyInteractionRadius), Params);

	const FVector Forward = FRotator(0.f, Rotation.Yaw, 0.f).Vector();
	AActor* Nearest       = nullptr;
	float   NearestDistSq = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || !Candidate->GetClass()->ImplementsInterface(UGInteractableInterface::StaticClass())) continue;

		// 등 뒤에 있는 것은 잡지 않는다. 높이 차는 무시하고 수평 방향만 본다
		FVector ToCandidate = Candidate->GetComponentsBoundingBox().GetCenter() - Center;
		ToCandidate.Z = 0.f;
		const float DistSq = ToCandidate.SizeSquared();
		if (DistSq > KINDA_SMALL_NUMBER && FVector::DotProduct(ToCandidate.GetUnsafeNormal(), Forward) < NearbyInteractionMinDot) continue;

		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest       = Candidate;
		}
	}

	return Nearest;
}

void UGInteractionComponent::DoInteract()
{
	if (FocusedActor)
	{
		if (FocusedActor->GetClass()->ImplementsInterface(UGInteractableInterface::StaticClass()))
		{
			G_LOG(TEXT("상호작용 실행: %s"), *FocusedActor->GetName());
			IGInteractableInterface::Execute_Interact(FocusedActor, GetOwner());
		}
	}
	else
	{
		G_WARN(TEXT("상호작용 대상이 없습니다."));
	}
}

