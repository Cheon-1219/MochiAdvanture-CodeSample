// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_SkyLaserProjectile.generated.h"

class AMA_TelegraphActor;

/**
 * 마우스 조준 위치에 데칼(예고)을 띄운 뒤, ProjectileSpeed에 비례한 딜레이 후
 * Niagara 이펙트와 함께 RadialDamage를 입히는 투사체.
 * 실제 비행은 없으며, 스폰 직후 TargetLocation으로 텔레포트한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_SkyLaserProjectile : public AMA_ProjectileBase
{
	GENERATED_BODY()

public:
	AMA_SkyLaserProjectile();

	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams) override;
	virtual void TryDestroy() override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<AMA_TelegraphActor> TelegraphActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UMaterialInterface> TelegraphMaterial = nullptr;

	/** 데칼 및 폭발 반경의 기준 크기 (cm). Scale과 곱해져 최종 크기 결정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float TelegraphBaseSize = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float ShakeInnerRadius = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float ShakeOuterRadius = 1000.f;

	/** ProjectileSpeed 최솟값(100)일 때 공격까지 걸리는 딜레이 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float DelayTimeAtMinSpeed = 3.f;

	/** ProjectileSpeed 최댓값(5000)일 때 공격까지 걸리는 딜레이 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float DelayTimeAtMaxSpeed = 0.5f;

private:
	FVector TargetLocation = FVector::ZeroVector;
	float Scale = 1.f;
	bool bDestroyStarted = false;

	UPROPERTY()
	TObjectPtr<AMA_TelegraphActor> TelegraphActor = nullptr;

	FTimerHandle StrikeTimerHandle;

	/** 딜레이 완료 시 호출. Niagara + RadialDamage 처리. */
	void OnStrike();
};
