// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_StatItemBase.generated.h"

class AMA_CharacterBase;

UCLASS()
class MOCHIADVANTURE_API AMA_StatItemBase : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMA_StatItemBase();
	
	UFUNCTION(BlueprintCallable, Category = "Item")
	void ApplyStatsItemToCharacter(AMA_CharacterBase* Character);
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FMAStatModifier GrantedStats;
};
