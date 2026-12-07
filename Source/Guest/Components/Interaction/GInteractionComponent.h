// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractTextChanged, const FText&, NewText);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GUEST_API UGInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UGInteractionComponent();

	void DoInteract();

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnInteractTextChanged OnInteractTextChanged;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	FText GetCurrentInteractText() const { return CurrentInteractText; }

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor; }
protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	AActor* FindInteractable() const;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	float InteractionRange = 300.0f;

	// 시선에 걸린 것이 없을 때 발 주변에서 대상을 찾는 반경
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float NearbyInteractionRadius = 180.0f;

	// 발 주변 탐색에서 정면으로 인정하는 범위. 바라보는 방향과의 내적이 이 값보다 작으면 제외한다
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float NearbyInteractionMinDot = 0.3f;

	UPROPERTY(VisibleInstanceOnly, Category = "Interaction")
	TObjectPtr<AActor> FocusedActor;

private:
	FText CurrentInteractText;



};