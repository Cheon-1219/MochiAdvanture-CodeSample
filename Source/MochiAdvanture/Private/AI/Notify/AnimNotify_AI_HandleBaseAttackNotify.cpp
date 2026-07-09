// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Notify/AnimNotify_AI_HandleBaseAttackNotify.h"

#include "AI/MA_AICharacterBase.h"

void UAnimNotify_AI_HandleBaseAttackNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                   const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	
	if (!MeshComp) return;
	
	if (!MeshComp->GetOwner()) return;
	
	AMA_AICharacterBase* Character = Cast<AMA_AICharacterBase>(MeshComp->GetOwner());
	if (!Character) return;
	
	Character->HandleAnimNotifyEvent(Name, DamageConstructor);
}
