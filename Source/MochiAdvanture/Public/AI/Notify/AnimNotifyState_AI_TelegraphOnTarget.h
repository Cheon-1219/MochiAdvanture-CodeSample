#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_AI_TelegraphOnTarget.generated.h"

class AMA_TelegraphActor;

UCLASS()
class MOCHIADVANTURE_API UAnimNotifyState_AI_TelegraphOnTarget : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	TSubclassOf<AMA_TelegraphActor> TelegraphActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	TObjectPtr<UMaterialInterface> TelegraphMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	FVector2D HalfExtent = FVector2D(100.f, 60.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	FTransform OffsetTransform = FTransform::Identity;

	/**
	 * 이 텔레그래프를 식별할 이름. 공격 노티파이의 Name과 맞추면
	 * GetCapturedTelegraphByName()으로 판정 위치를 재사용할 수 있음.
	 * 비워두면 기존 동작(GetCapturedTelegraph)과 동일.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	FName TelegraphName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telegraph")
	bool bRandomYaw = false;

	UPROPERTY()
	TMap<TWeakObjectPtr<USkeletalMeshComponent>, TObjectPtr<AMA_TelegraphActor>> SpawnedTelegraphs;
};
