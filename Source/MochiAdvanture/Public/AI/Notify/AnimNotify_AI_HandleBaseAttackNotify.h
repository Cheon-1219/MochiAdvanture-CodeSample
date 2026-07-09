// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_AI_HandleBaseAttackNotify.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)
struct FAIDamageConstructor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FVector HalfExtent = FVector(100.f, 60.f, 80.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FTransform OffsetTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	float ProjectileScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	float ProjectileSpeed = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	float ProjectileRange = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	UMaterialInterface* ProjectileMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bDrawDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	float DebugDrawTime = 2.f;
};


UCLASS()
class MOCHIADVANTURE_API UAnimNotify_AI_HandleBaseAttackNotify : public UAnimNotify
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category = "Name")
	FName Name = NAME_None;
	
	UPROPERTY(EditAnywhere, Category = "Damage")
	FAIDamageConstructor DamageConstructor;
	
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
