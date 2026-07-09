// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Notify/AnimNotifyState_AI_ClearFocus.h"

#include "AI/MA_AICharacterBase.h"
#include "AI/MA_AIControllerBase.h"

void UAnimNotifyState_AI_ClearFocus::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                 float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	AMA_AICharacterBase* Chara = Cast<AMA_AICharacterBase>(MeshComp->GetOwner());
	if (!Chara) return;
	
	AMA_AIControllerBase* AIController = Chara->GetController<AMA_AIControllerBase>();
	if (!AIController) return;
	
	AIController->ClearFocus(EAIFocusPriority::Gameplay);
}

void UAnimNotifyState_AI_ClearFocus::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	
	AMA_AICharacterBase* Chara = Cast<AMA_AICharacterBase>(MeshComp->GetOwner());
	if (!Chara) return;
	
	AMA_AIControllerBase* AIController = Chara->GetController<AMA_AIControllerBase>();
	if (!AIController) return;
	
	AIController->SetFocus(Chara->GetTargetActor(), EAIFocusPriority::Gameplay);
}
