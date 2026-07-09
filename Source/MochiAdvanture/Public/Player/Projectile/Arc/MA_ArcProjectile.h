// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_ArcProjectile.generated.h"

class AMA_TelegraphActor;

UCLASS()
class MOCHIADVANTURE_API AMA_ArcProjectile : public AMA_ProjectileBase
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMA_ArcProjectile();

protected:
	virtual void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
	
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;
	
	virtual void TryDestroy() override;

	virtual void ApplyImpactEffect();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<AMA_TelegraphActor> TelegraphActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UMaterialInterface> TelegraphMaterial = nullptr;

	/** 데칼 및 폭발 반경의 기준 크기 (cm). Scale과 곱해져 최종 크기 결정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float TelegraphBaseSize = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float ArriveAcceptanceRadius = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float ShakeInnerRadius = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float ShakeOuterRadius = 1000.f;

	/** ProjectileSpeed 최솟값(100)일 때 도착까지 걸리는 시간 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float FlightTimeAtMinSpeed = 5.f;

	/** ProjectileSpeed 최댓값(5000)일 때 도착까지 걸리는 시간 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float FlightTimeAtMaxSpeed = 0.5f;

	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY()
	float Scale = 1.f;

	UPROPERTY()
	TObjectPtr<AMA_TelegraphActor> TelegraphActor = nullptr;

	UPROPERTY()
	bool bDestroyStarted = false;

	UPROPERTY()
	bool bHitted = false;
	
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams) override;
};
