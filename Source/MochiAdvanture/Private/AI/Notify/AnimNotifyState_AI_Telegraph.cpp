#include "AI/Notify/AnimNotifyState_AI_Telegraph.h"

#include "AI/MA_AICharacterBase.h"
#include "AI/MA_TelegraphActor.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

FString UAnimNotifyState_AI_Telegraph::GetNotifyName_Implementation() const
{
	return TEXT("Telegraph");
}

void UAnimNotifyState_AI_Telegraph::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AMA_AICharacterBase* OwnerCharacter = Cast<AMA_AICharacterBase>(MeshComp->GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (!TelegraphActorClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[AnimNotify_Telegraph] NotifyBegin: TelegraphActorClass가 설정되지 않았습니다 (%s). AnimNotify 속성에서 클래스를 할당하세요."), *OwnerCharacter->GetName());
		return;
	}

	float EffectiveDuration = TotalDuration;
	if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			const float PlayRate = FMath::Max(AnimInstance->Montage_GetPlayRate(Montage), KINDA_SMALL_NUMBER);
			EffectiveDuration = TotalDuration / PlayRate;
		}
	}

	FTransform FinalOffset = OffsetTransform;
	if (bRandomYaw)
	{
		float RandomYaw = FMath::RandRange(0.f, 360.f);
		FinalOffset.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(RandomYaw)));
	}

	AMA_TelegraphActor* SpawnedActor = OwnerCharacter->SpawnTelegraph(
		TelegraphActorClass,
		TelegraphMaterial,
		HalfExtent,
		FinalOffset,
		TelegraphName
	);

	if (!SpawnedActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AnimNotify_Telegraph] NotifyBegin: TelegraphActor 스폰 실패 (%s)."), *OwnerCharacter->GetName());
		return;
	}

	SpawnedActor->StartFillProgress(EffectiveDuration);
	SpawnedTelegraphs.Add(MeshComp, SpawnedActor);
}

void UAnimNotifyState_AI_Telegraph::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AMA_AICharacterBase* OwnerCharacter = Cast<AMA_AICharacterBase>(MeshComp->GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	TObjectPtr<AMA_TelegraphActor>* FoundActor = SpawnedTelegraphs.Find(MeshComp);
	if (!FoundActor)
	{
		return;
	}

	OwnerCharacter->DestroyTelegraph(*FoundActor);
	SpawnedTelegraphs.Remove(MeshComp);
}
