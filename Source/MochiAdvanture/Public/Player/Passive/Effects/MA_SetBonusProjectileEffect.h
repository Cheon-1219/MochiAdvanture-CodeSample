#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_SetBonusProjectileEffect.generated.h"

class UDamageType;

/**
 * 세트 보상으로 기본 공격 volley에 속성 추가 투사체를 섞는 패시브 효과.
 * 추가 투사체는 기본 투사체와 합쳐진 전체 발사 수 기준으로 같은 SpreadAngle 안에 배치된다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_SetBonusProjectileEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 기본 공격 1회마다 추가할 투사체 수. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile", meta = (ClampMin = "0"))
	int32 ExtraProjectileCount = 0;

	/** 추가 투사체에 사용할 Projectile BP. 비어 있으면 현재 기본 공격 ProjectileClass를 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile")
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	/** 추가 투사체 데미지 배율. 0.5면 원본 공격 데미지의 절반이다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 0.0f;

	/** 추가 투사체가 섞일 때 전체 volley에 더할 분산각. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile", meta = (ClampMin = "0.0"))
	float SpreadAngleAdd = 5.f;

	/** 추가 투사체의 직접 피해에 사용할 DamageType. 비어 있으면 원본 투사체 DamageType을 유지한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile")
	TSubclassOf<UDamageType> DamageTypeClass;

	/** true면 추가 투사체에도 현재 활성 ProjectileEffect 목록을 싣는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile")
	bool bCanTriggerProjectileEffects = true;

	/** true면 원본 투사체의 Material을 물려받는다. false면 Projectile BP의 기본 외형을 유지한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Set Bonus Projectile")
	bool bInheritSourceMaterial = false;

	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void CollectProjectileVolleySlots(const FMAAdditionalProjectileFireContext& Context, TArray<FMAProjectileVolleySlot>& OutSlots, float& SpreadAngle) override;
};
