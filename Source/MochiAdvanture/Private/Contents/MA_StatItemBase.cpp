// Fill out your copyright notice in the Description page of Project Settings.


#include "Contents/MA_StatItemBase.h"

#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"


// Sets default values
AMA_StatItemBase::AMA_StatItemBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
}

void AMA_StatItemBase::ApplyStatsItemToCharacter(AMA_CharacterBase* Character)
{
	if (!Character) return;
	
	AMA_PlayerStateBase* PS = Character->GetMAPlayerState();
	if (!PS) return;
	
	PS->AddStatModifier(GrantedStats);
}
