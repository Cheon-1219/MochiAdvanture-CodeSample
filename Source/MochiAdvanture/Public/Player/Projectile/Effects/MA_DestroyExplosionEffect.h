#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "MA_DestroyExplosionEffect.generated.h"

class UDamageType;
class UNiagaraSystem;

/**
 * 투사체 소멸 시 폭발 효과.
 * 투사체가 소멸하는 위치를 중심으로 BaseExplosionRadius 기반 범위 안의 모든 AI에게
 * BaseDamage + SourceDamage * DamageReceiveMultiplier 만큼의 데미지를 입힌다.
 *
 * 에디터 설정:
 *   BaseExplosionRadius - 폭발 범위 (cm)
 *   DamageReceiveMultiplier - 폭발 데미지 수신 배율 (0~5)
 *   FalloffExponent - 거리 기반 데미지 감쇠 지수 (1 = 선형, 0 = 감쇠 없음)
 *   ExplosionVFX    - 폭발 Niagara 에셋 (nullptr이면 VFX 없이 데미지만 적용)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DestroyExplosionEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ToolTip = "투사체 소멸 폭발 반경의 기본값입니다. 최종 폭발 반경 = BaseExplosionRadius + Source ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 소멸 폭발이 더 넓게 닿습니다."))
	float BaseExplosionRadius = 0.f;

	/** Source ProjectileScale 스탯을 폭발 반경에 더하는 배율. 0이면 Source ProjectileScale을 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 투사체 소멸 폭발 반경에 더하는 배율입니다. 최종 폭발 반경 = BaseExplosionRadius + Source ProjectileScale * 이 값. 투사체 크기가 높을수록 소멸 폭발이 더 넓게 닿습니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ToolTip = "투사체 소멸 폭발 데미지의 기본값입니다. 최종 폭발 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ClampMin = "0.0", ClampMax = "5.0", ToolTip = "Source Damage를 투사체 소멸 폭발 데미지에 더하는 배율입니다. 최종 폭발 데미지 = BaseDamage + Source Damage * 이 값. 값이 클수록 원본 투사체 데미지가 소멸 폭발 데미지에 더 크게 반영됩니다."))
	float DamageReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0.0", ToolTip = "거리 기반 데미지 감쇠 지수입니다. 0이면 균일 데미지, 1이면 선형 감쇠, 2이면 제곱 감쇠로 처리됩니다."))
	float FalloffExponent = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ToolTip = "투사체 소멸 폭발 위치에 스폰할 Niagara VFX입니다. 비어 있으면 VFX 없이 데미지만 적용합니다."))
	TObjectPtr<UNiagaraSystem> ExplosionVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ToolTip = "투사체 소멸 폭발 데미지에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 폭발 VFX 기본 크기. AddStack에서 누적된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0.0", ToolTip = "투사체 소멸 폭발 VFX의 기본 크기입니다. AddStack에서 누적됩니다."))
	FVector ExplosionVFXScale = FVector::OneVector;

	virtual void OnProjectileDestroyWithContext(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context) override;

	/** BaseExplosionRadius와 DamageReceiveMultiplier를 Stack의 값만큼 누적. FalloffExponent는 Stack 값으로 교체. */
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	float ComputeMaxExplosionDamage(const FMAProjectileEventInfo& Info) const;
	float ComputeEffectiveExplosionRadius(const FMAProjectileEventInfo& Info) const;
};
