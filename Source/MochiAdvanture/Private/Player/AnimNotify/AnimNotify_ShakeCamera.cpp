// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AnimNotify/AnimNotify_ShakeCamera.h"

#include "Utility/MA_EffectFunctionLibrary.h"

void UAnimNotify_ShakeCamera::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		UMA_EffectFunctionLibrary::ShakeCamera(MeshComp, ShakeClass, ShakeScale);
	}
}
