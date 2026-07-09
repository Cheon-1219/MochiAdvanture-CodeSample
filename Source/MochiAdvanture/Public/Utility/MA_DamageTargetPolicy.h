#pragma once

#include "CoreMinimal.h"
#include "MA_DamageTargetPolicy.generated.h"

class AActor;
class UPrimitiveComponent;

UENUM(BlueprintType)
enum class EMADamageTargetPolicy : uint8
{
	AllCharactersAndDamageable,
	PlayerProjectileTargets,
	EnemyProjectileTargets
};

namespace MADamageTargetPolicy
{
	EMADamageTargetPolicy FromProjectileCollisionProfile(FName CollisionProfileName);
	bool CanDamageTarget(AActor* Actor, EMADamageTargetPolicy TargetPolicy);
	void ApplyCollisionResponses(UPrimitiveComponent* Component, EMADamageTargetPolicy TargetPolicy);
}
