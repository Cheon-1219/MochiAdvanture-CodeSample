#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Utility/MA_IntervalTimerState.h"
#include "MA_AutoShootPassiveEffect.generated.h"

/**
 * 일정 간격으로 주변 가장 가까운 적에게 투사체를 자동 발사하는 패시브 효과.
 * AddStack 시 Base 수치와 PlayerStat 수신 배율이 함께 누적된다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_AutoShootPassiveEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot", meta = (ToolTip = "자동 사격에 사용할 투사체 클래스입니다. 비어 있으면 자동 사격이 발생하지 않습니다."))
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 자동 사격 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 투사체 크기의 기본값입니다. 최종 크기 = BaseScale + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 자동 사격 탄과 판정이 커집니다."))
	float BaseScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 자동 사격 투사체 크기에 더하는 배율입니다. 최종 크기 = BaseScale + Final ProjectileScale * 이 값. ProjectileScale이 높을수록 자동 사격 탄과 판정이 커집니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격의 탐색/비행 범위 기본값입니다. 최종 범위 = BaseRange + Final Range * RangeReceiveMultiplier. 값이 클수록 더 먼 적을 찾아 쏘고 투사체도 더 멀리 날아갑니다."))
	float BaseRange = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 자동 사격의 탐색/비행 범위에 더하는 배율입니다. 최종 범위 = BaseRange + Final Range * 이 값. Range가 높을수록 더 먼 적을 찾아 쏘고 투사체도 더 멀리 날아갑니다."))
	float RangeReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 투사체 속도의 기본값입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * ProjectileSpeedReceiveMultiplier. 값이 클수록 자동 사격 탄이 더 빠르게 날아갑니다."))
	float BaseProjectileSpeed = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileSpeed 스탯을 자동 사격 투사체 속도에 더하는 배율입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * 이 값. ProjectileSpeed가 높을수록 자동 사격 탄이 더 빠르게 날아갑니다."))
	float ProjectileSpeedReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 관통 수의 기본값입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * PierceReceiveMultiplier). 값이 클수록 한 탄이 더 많은 대상을 관통합니다."))
	int32 BasePierce = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Pierce 스탯을 자동 사격 관통 수에 더하는 배율입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * 이 값)."))
	float PierceReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 발사 수의 기본값입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * ProjectileCountReceiveMultiplier). 값이 클수록 한 번에 더 많은 탄을 발사합니다."))
	int32 BaseProjectileCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileCount 스탯을 자동 사격 발사 수에 더하는 배율입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * 이 값)."))
	float ProjectileCountReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 분산각의 기본값입니다. 최종 분산각 = BaseSpreadAngle + Final SpreadAngle * SpreadAngleReceiveMultiplier. 값이 클수록 여러 탄이 더 넓게 퍼집니다."))
	float BaseSpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "SpreadAngle 스탯을 자동 사격 분산각에 더하는 배율입니다. 최종 분산각 = BaseSpreadAngle + Final SpreadAngle * 이 값."))
	float SpreadAngleReceiveMultiplier = 1.f;

	/** 발사 간격 (초). 실제 타이머는 최소 0.5초로 클램프. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ToolTip = "자동 사격 발사 간격의 기본값입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * AttackSpeedReceiveMultiplier). 값이 작을수록 자동 사격이 더 자주 나갑니다."))
	float BaseFireInterval = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "AttackSpeed 스탯으로 자동 사격 간격을 줄이는 배율입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * 이 값). 공격속도가 높을수록 자동 사격이 더 자주 나갑니다."))
	float AttackSpeedReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AutoShoot", meta = (ToolTip = "자동 사격 투사체가 피격 시 Projectile Effect를 발동할지 여부입니다."))
	bool bCanTriggerProjectileEffects = true;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> CachedPlayerState;

	FTimerHandle FireTimerHandle;
	FMAIntervalTimerState FireIntervalTimerState;

	void FireAtNearestEnemy();
	AActor* FindNearestEnemy() const;
	void HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats);
	void RefreshFireTimer(bool bPreserveProgress);
	FMAPlayerStatSet GetCurrentStats() const;
	float ComputeDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveRange(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveSpreadAngle(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveFireInterval(const FMAPlayerStatSet& Stats) const;
};
