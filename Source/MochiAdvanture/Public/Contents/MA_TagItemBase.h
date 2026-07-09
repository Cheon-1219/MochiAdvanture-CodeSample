// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "MA_TagItemBase.generated.h"

class AMA_CharacterBase;

UCLASS()
class MOCHIADVANTURE_API AMA_TagItemBase : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMA_TagItemBase();
	
	UFUNCTION(BlueprintCallable, Category = "Item")
	void ApplyTagItemToCharacter(AMA_CharacterBase* Character);
	
	UFUNCTION(BlueprintCallable, Category = "Item")
	void RemoveTagItemToCharacter(AMA_CharacterBase* Character);
	
	UFUNCTION(BlueprintPure, Category="Item")
	const FGameplayTagContainer& GetGrantedTags() const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Item")
	FGameplayTagContainer GrantedTags;
};
