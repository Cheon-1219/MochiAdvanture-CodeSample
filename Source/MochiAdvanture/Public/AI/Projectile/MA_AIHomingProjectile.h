#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_AIHomingProjectile.generated.h"

UCLASS()
class MOCHIADVANTURE_API AMA_AIHomingProjectile : public AMA_ProjectileBase
{
	GENERATED_BODY()

public:
	AMA_AIHomingProjectile();

protected:
	virtual void BeginPlay() override;

	virtual void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult) override;

	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;

public:
	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Homing")
	float HomingAccelerationMagnitude = 2000.f;
};
