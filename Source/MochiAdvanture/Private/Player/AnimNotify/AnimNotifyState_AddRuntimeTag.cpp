// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AnimNotify/AnimNotifyState_AddRuntimeTag.h"

#include "Player/MA_CharacterBase.h"

void UAnimNotifyState_AddRuntimeTag::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                              float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;
	
	Character->AddRuntimeTag(Tag);
}

void UAnimNotifyState_AddRuntimeTag::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	
	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;
	
	Character->RemoveRuntimeTag(Tag);
}

FString UAnimNotifyState_AddRuntimeTag::GetNotifyName_Implementation() const
{
	if (Tag.IsValid())
	{
		return Tag.ToString();
	}
	
	return Super::GetNotifyName_Implementation();
}
