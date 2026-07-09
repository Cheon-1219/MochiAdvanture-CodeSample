// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AnimNotify/AnimNotify_FireProjectile.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CombatComponent.h"

void UAnimNotify_FireProjectile::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                   const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	
	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;

	UMA_CombatComponent* Combat = Character->GetMACombatComponent();
	if (!Combat) return;

	Combat->FireProjectile(MuzzleSocketName);
}
