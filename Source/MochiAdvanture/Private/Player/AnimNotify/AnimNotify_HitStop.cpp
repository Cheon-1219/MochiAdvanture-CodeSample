// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AnimNotify/AnimNotify_HitStop.h"

#include "Utility/MA_EffectFunctionLibrary.h"

void UAnimNotify_HitStop::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		UMA_EffectFunctionLibrary::PlayHitStop(MeshComp, TimeDilation, Duration);
	}
}
