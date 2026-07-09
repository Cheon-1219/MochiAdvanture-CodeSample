// Fill out your copyright notice in the Description page of Project Settings.


#include "Contents/MA_TagItemBase.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

// TODO :: MA 현재 아이템은 액터로 구현했지만... 테스트용임! 실제로는 UI에서 Tag를 부여하는 식으로 진행될 것!!

// Sets default values
AMA_TagItemBase::AMA_TagItemBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
}

void AMA_TagItemBase::ApplyTagItemToCharacter(AMA_CharacterBase* Character)
{
	if (!Character) return;
	
	AMA_PlayerStateBase* PS = Character->GetMAPlayerState();
	if (!PS) return;
	
	PS->AddPersistentTags(GrantedTags);
	
	UMA_CombatComponent* CombatComponent = Character->GetMACombatComponent();
	if (!CombatComponent) return;
	
	// CombatComponent->RefreshAttackStyle();
}

void AMA_TagItemBase::RemoveTagItemToCharacter(AMA_CharacterBase* Character)
{
	if (!Character) return;
	
	AMA_PlayerStateBase* PS = Character->GetMAPlayerState();
	if (!PS) return;
	
	PS->RemovePersistentTags(GrantedTags);
	
	UMA_CombatComponent* CombatComponent = Character->GetMACombatComponent();
	if (!CombatComponent) return;
	
	// CombatComponent->RefreshAttackStyle();
}

const FGameplayTagContainer& AMA_TagItemBase::GetGrantedTags() const
{
	return GrantedTags;
}


