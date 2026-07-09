#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_SplitEffect.generated.h"

/**
 * 투사체 피격 시 방사형으로 분열 투사체를 스폰하는 효과.
 * Base 수치에 피격 투사체의 스탯 수신 배율을 더해 분열 투사체에 적용한다.
 * Pierce는 계산 후 반올림하며 최소 1이 보장된다.
 *
 * 에디터 설정:
 *   SplitProjectileClass - 스폰할 분열 투사체 Blueprint 클래스 (필수)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_SplitEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	UMA_SplitEffect();

	/** 스폰할 분열 투사체 클래스. nullptr이면 분열이 발생하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split", meta = (ToolTip = "스폰할 분열 투사체 클래스입니다. 비어 있으면 분열이 발생하지 않습니다."))
	TSubclassOf<AMA_ProjectileBase> SplitProjectileClass;

	/** 분열 투사체 수. AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split", meta = (ClampMin = "0", ToolTip = "피격 시 방사형으로 생성할 분열 투사체 수입니다. AddStack마다 누적됩니다."))
	int32 SplitCount = 3;

	/** 분열 투사체의 직접 피해에 사용할 DamageType. 비어 있으면 기본 DamageType을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split", meta = (ToolTip = "분열 투사체의 직접 피해에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ToolTip = "분열 투사체 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Damage를 분열 투사체 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Source Damage * 이 값."))
	float DamageReceiveMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ToolTip = "분열 투사체 관통 수의 기본값입니다. 최종 관통 = BasePierce + RoundToInt(Source Pierce * PierceReceiveMultiplier). 값이 클수록 분열 탄이 더 많은 대상을 관통합니다."))
	int32 BasePierce = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Pierce를 분열 투사체 관통 수에 더하는 배율입니다. 최종 관통 = BasePierce + RoundToInt(Source Pierce * 이 값)."))
	float PierceReceiveMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ToolTip = "분열 투사체 사거리의 기본값입니다. 최종 사거리 = BaseRange + Source Range * RangeReceiveMultiplier. 값이 클수록 분열 탄이 더 멀리 날아갑니다."))
	float BaseRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Range를 분열 투사체 사거리에 더하는 배율입니다. 최종 사거리 = BaseRange + Source Range * 이 값."))
	float RangeReceiveMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ToolTip = "분열 투사체 크기의 기본값입니다. 최종 크기 = BaseScale + Source ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 분열 탄과 판정이 커집니다."))
	float BaseScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source ProjectileScale을 분열 투사체 크기에 더하는 배율입니다. 최종 크기 = BaseScale + Source ProjectileScale * 이 값."))
	float ProjectileScaleReceiveMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ToolTip = "분열 투사체 속도의 기본값입니다. 최종 속도 = BaseProjectileSpeed + Source ProjectileSpeed * ProjectileSpeedReceiveMultiplier. 값이 클수록 분열 탄이 더 빠르게 날아갑니다."))
	float BaseProjectileSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Split|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source ProjectileSpeed를 분열 투사체 속도에 더하는 배율입니다. 최종 속도 = BaseProjectileSpeed + Source ProjectileSpeed * 이 값."))
	float ProjectileSpeedReceiveMultiplier = 1.0f;

	virtual void OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context) override;
	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
};
