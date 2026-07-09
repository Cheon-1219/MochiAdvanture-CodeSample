#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "MA_ExplosionEffect.generated.h"

class UNiagaraSystem;

/**
 * 폭발 효과.
 * 투사체 피격 위치를 중심으로 BaseExplosionRadius 기반 범위 안의 모든 AI(피격 대상 포함)에게
 * BaseDamage + SourceDamage * DamageReceiveMultiplier 만큼의 추가 데미지를 입힌다.
 *
 * 에디터 설정:
 *   BaseExplosionRadius - 폭발 범위 (cm)
 *   DamageReceiveMultiplier - 폭발 데미지 수신 배율 (0~5)
 *   FalloffExponent - 거리 기반 데미지 감쇠 지수 (1 = 선형, 0 = 감쇠 없음)
 *   ExplosionVFX    - 폭발 Niagara 에셋 (nullptr이면 VFX 없이 데미지만 적용)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_ExplosionEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	/**
	 * 폭발 범위 기본 반경 (cm). AddStack에서 누적된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ToolTip = "폭발 반경의 기본값입니다. 최종 폭발 반경 = BaseExplosionRadius + Source ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 더 넓은 폭발로 여러 적을 맞히기 쉬워집니다."))
	float BaseExplosionRadius = 0.f;

	/** Source ProjectileScale 스탯을 폭발 반경에 더하는 배율. 0이면 Source ProjectileScale을 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 폭발 반경에 더하는 배율입니다. 최종 폭발 반경 = BaseExplosionRadius + Source ProjectileScale * 이 값. 투사체 크기가 높을수록 더 넓은 폭발로 여러 적을 맞히기 쉬워집니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ToolTip = "폭발 데미지의 기본값입니다. 최종 폭발 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	/**
	 * 폭발 데미지 수신 배율 (0~5). Source Damage에 곱해 BaseDamage에 더한다. AddStack에서 누적된다.
	 * CDO 기본값은 0 — 아이템 없이는 폭발 데미지가 발생하지 않는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|Stat Receive", meta = (ClampMin = "0.0", ClampMax = "5.0", ToolTip = "Source Damage를 폭발 데미지에 더하는 배율입니다. 최종 폭발 데미지 = BaseDamage + Source Damage * 이 값. 값이 클수록 원본 투사체 데미지가 폭발 데미지에 더 크게 반영됩니다."))
	float DamageReceiveMultiplier = 0.f;

	/**
	 * 거리 기반 데미지 감쇠 지수.
	 * 0이면 범위 전체에 균일 데미지, 1이면 선형 감쇠, 2이면 제곱 감쇠.
	 * AddStack에서는 누적하지 않고 마지막 스택의 값을 사용한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0.0", ToolTip = "거리 기반 데미지 감쇠 지수입니다. 0이면 균일 데미지, 1이면 선형 감쇠, 2이면 제곱 감쇠로 처리됩니다."))
	float FalloffExponent = 2.f;

	/**
	 * 폭발 VFX. 피격 위치에 스폰된다.
	 * nullptr이면 VFX 없이 데미지만 적용.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ToolTip = "폭발 위치에 스폰할 Niagara VFX입니다. 비어 있으면 VFX 없이 데미지만 적용합니다."))
	TObjectPtr<UNiagaraSystem> ExplosionVFX = nullptr;

	/** 폭발 VFX 기본 크기. 데미지 비례 배율이 이 값에 곱해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0.0", ToolTip = "폭발 VFX의 기본 크기입니다. 데미지 비례 배율이 이 값에 곱해집니다."))
	FVector ExplosionVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion|VFX Damage Scale", meta = (ToolTip = "폭발 데미지 크기에 따라 VFX 크기를 보정하는 설정입니다."))
	FMAEffectVFXDamageScaleSettings DamageVFXScaleSettings;

	virtual void OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context) override;
	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) override;

	/** BaseExplosionRadius와 DamageReceiveMultiplier를 Stack의 값만큼 누적. FalloffExponent는 Stack 값으로 교체. */
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	float ComputeMaxExplosionDamage(const FMAProjectileEventInfo& Info) const;
	float ComputeEffectiveExplosionRadius(const FMAProjectileEventInfo& Info) const;
};
