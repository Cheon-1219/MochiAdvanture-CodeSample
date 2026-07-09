#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "MA_ChainLightningEffect.generated.h"

class UNiagaraSystem;
class UDamageType;

/**
 * 체인 라이트닝 효과.
 * 최초 피격 대상 주변의 AI를 순차적으로 타격한다.
 * 첫 체인 데미지는 BaseDamage + SourceDamage * DamageReceiveMultiplier이며,
 * 매 체인마다 데미지가 DamageReceiveMultiplier배 감소하고 데미지가 1 이하가 되면 중단한다.
 *
 * 에디터 설정:
 *   DamageReceiveMultiplier - 체인 데미지 수신/감쇠 배율 (0~0.9)
 *   BaseJumpRadius  - 다음 타겟 탐색 반경 (cm)
 *   BeamVFX     - 체인 빔 Niagara 에셋 (BeamEnd Vector 파라미터 필요)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_ChainLightningEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	UMA_ChainLightningEffect();

	/**
	 * 체인 기본 데미지. AddStack에서 누적된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|Stat Receive", meta = (ToolTip = "체인 라이트닝 첫 타격 데미지의 기본값입니다. 최종 첫 체인 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	/**
	 * Source Damage 수신 배율이자 매 체인마다 이전 데미지에 곱하는 감쇠 비율 (0~0.9). AddStack에서 누적된다.
	 * CDO 기본값은 0.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|Stat Receive", meta = (ClampMin = "0.0", ClampMax = "0.9", ToolTip = "Source Damage를 체인 데미지에 더하는 배율입니다. 최종 첫 체인 데미지 = BaseDamage + Source Damage * 이 값. 같은 값이 다음 체인 감쇠에도 사용됩니다."))
	float DamageReceiveMultiplier = 0.f;

	/** 다음 체인 타겟을 탐색할 반경 (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|Stat Receive", meta = (ToolTip = "다음 전이 대상 탐색 반경의 기본값입니다. 최종 전이 반경 = BaseJumpRadius + Source Range * RangeReceiveMultiplier. 값이 클수록 멀리 있는 적에게도 번개가 이어집니다."))
	float BaseJumpRadius = 500.f;

	/** Source Range 스탯을 다음 전이 탐색 반경에 더하는 배율. 0이면 Source Range를 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 다음 전이 대상 탐색 반경에 더하는 배율입니다. 최종 전이 반경 = BaseJumpRadius + Source Range * 이 값. Range가 높을수록 멀리 있는 적에게도 번개가 이어집니다."))
	float RangeReceiveMultiplier = 0.f;

	/**
	 * 체인 빔 VFX. SpawnSystemAtLocation으로 출발 위치에 스폰되며,
	 * Niagara 시스템에 "BeamEnd" (Vector) 파라미터가 있으면 도착 위치가 자동 설정된다.
	 * nullptr이면 VFX 없이 데미지만 적용.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning", meta = (ToolTip = "체인 빔으로 표시할 Niagara VFX입니다. BeamEnd Vector 파라미터가 있으면 도착 위치가 자동 설정되며, 비어 있으면 VFX 없이 데미지만 적용합니다."))
	TObjectPtr<UNiagaraSystem> BeamVFX = nullptr;

	/** 체인 빔 VFX 기본 크기. 데미지 비례 배율이 이 값에 곱해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning", meta = (ClampMin = "0.0", ToolTip = "체인 빔 VFX의 기본 크기입니다. 데미지 비례 배율이 이 값에 곱해집니다."))
	FVector BeamVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|VFX Damage Scale", meta = (ToolTip = "체인 데미지 크기에 따라 VFX 크기를 보정하는 설정입니다."))
	FMAEffectVFXDamageScaleSettings DamageVFXScaleSettings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChainLightning|Damage Type", meta = (ToolTip = "체인 라이트닝 피해에 사용할 DamageType입니다. 기본값은 전기 DamageType입니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	virtual void OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context) override;
	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) override;

	/** BaseDamage, DamageReceiveMultiplier와 반경 수치를 누적한다. */
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	float ComputeInitialChainDamage(const FMAProjectileEventInfo& Info) const;
	float ComputeEffectiveJumpRadius(const FMAProjectileEventInfo& Info) const;
	TSubclassOf<UDamageType> ResolveDamageTypeClass() const;
	float GetDamageTypeScaleMultiplier(const FMAEffectCascadeSource& Source) const;
};
