// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_StraightProjectile.generated.h"

UCLASS()
class MOCHIADVANTURE_API AMA_StraightProjectile : public AMA_ProjectileBase
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMA_StraightProjectile();

protected:
	virtual void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
	
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;
	
protected:
	/** ProjectileSpeed에 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float SpeedMultiplier = 1.f;

	/** Range에 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float RangeMultiplier = 1.f;

	/** SpawnEffect 크기에 CurrentScale 기준으로 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|VFX")
	FVector SpawnEffectScaleMultiplier = FVector::OneVector;

	/** DestroyEffect 크기에 CurrentScale 기준으로 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|VFX")
	FVector DestroyEffectScaleMultiplier = FVector::OneVector;

	/** HitEffect 크기에 CurrentScale 기준으로 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|VFX")
	FVector HitEffectScaleMultiplier = FVector::OneVector;

	virtual FVector GetSpawnEffectScale() const override;
	virtual FVector GetDestroyEffectScale() const override;
	virtual FVector GetHitEffectScale() const override;

public:
	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams) override;
};
