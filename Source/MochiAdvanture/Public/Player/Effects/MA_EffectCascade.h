#pragma once

#include "CoreMinimal.h"
#include "Player/Effects/MA_EffectBase.h"
#include "MA_EffectCascade.generated.h"

class AMA_ProjectileBase;
class UMA_ProjectileEffect;
struct FMAProjectileEventInfo;

/** Effect가 다른 Effect를 발동시키는 연쇄 경로의 실행 컨텍스트. */
USTRUCT(BlueprintType)
struct FMAEffectCascadeContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TArray<TSubclassOf<UMA_EffectBase>> TriggeredEffectClasses;

	UPROPERTY(BlueprintReadWrite)
	bool bTriggeredByAnotherEffect = false;

	bool HasTriggered(const UClass* EffectClass) const;
	void AddTriggered(const UClass* EffectClass);
};

/** Projectile 인스턴스가 없더라도 Effect 연쇄에 필요한 실행 주체 정보를 전달한다. */
struct FMAEffectCascadeSource
{
	UWorld* World = nullptr;
	AActor* Owner = nullptr;
	APawn* Instigator = nullptr;
	AController* Controller = nullptr;
	AActor* DamageCauser = nullptr;
	AActor* SourceActor = nullptr;
	AMA_ProjectileBase* Projectile = nullptr;
	const TArray<TObjectPtr<UMA_ProjectileEffect>>* Effects = nullptr;
	FName CollisionProfileName = FName(TEXT("PlayerProjectile"));
	FVector SourceForward = FVector::ForwardVector;

	static FMAEffectCascadeSource FromProjectile(AMA_ProjectileBase* Projectile);
};

namespace MAEffectCascade
{
	inline constexpr float MinDispatchDamage = 1.f;

	inline bool CanApplyAdditionalDamage(float Damage)
	{
		return Damage > MinDispatchDamage;
	}

	void DispatchHitEffects(
		const TArray<TObjectPtr<UMA_ProjectileEffect>>& Effects,
		AActor* HitActor,
		FVector EffectLocation,
		const FMAProjectileEventInfo& Info,
		const FMAEffectCascadeContext& Context,
		const FMAEffectCascadeSource& Source
	);
}
