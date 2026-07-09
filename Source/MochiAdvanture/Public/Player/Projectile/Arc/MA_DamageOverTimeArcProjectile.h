#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Arc/MA_ArcProjectile.h"
#include "MA_DamageOverTimeArcProjectile.generated.h"

class AMA_DamageOverTimeActor;
class UDamageType;

UCLASS()
class MOCHIADVANTURE_API AMA_DamageOverTimeArcProjectile : public AMA_ArcProjectile
{
	GENERATED_BODY()

public:
	void SetDamageTypeClass(TSubclassOf<UDamageType> InDamageTypeClass);

protected:
	virtual void ApplyImpactEffect() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage Over Time")
	TSubclassOf<AMA_DamageOverTimeActor> DamageOverTimeActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage Over Time", meta = (ClampMin = "0.05"))
	float DamageInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage Over Time", meta = (ClampMin = "0.0"))
	float DamageDuration = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage Over Time")
	TSubclassOf<UDamageType> DamageOverTimeDamageTypeClass;
};
