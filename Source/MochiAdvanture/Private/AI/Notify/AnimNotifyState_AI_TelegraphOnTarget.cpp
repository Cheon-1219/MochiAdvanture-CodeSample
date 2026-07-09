#include "AI/Notify/AnimNotifyState_AI_TelegraphOnTarget.h"

#include "AI/MA_AICharacterBase.h"
#include "AI/MA_TelegraphActor.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

FString UAnimNotifyState_AI_TelegraphOnTarget::GetNotifyName_Implementation() const
{
	return TEXT("TelegraphOnTarget");
}

void UAnimNotifyState_AI_TelegraphOnTarget::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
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

	AMA_TelegraphActor* SpawnedActor = OwnerCharacter->SpawnTelegraphOnTarget(
		TelegraphActorClass,
		TelegraphMaterial,
		HalfExtent,
		FinalOffset,
		TelegraphName
	);

	if (SpawnedActor)
	{
		SpawnedActor->StartFillProgress(EffectiveDuration);
		SpawnedTelegraphs.Add(MeshComp, SpawnedActor);
	}
}

void UAnimNotifyState_AI_TelegraphOnTarget::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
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
