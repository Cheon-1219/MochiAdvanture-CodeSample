#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Utility/MA_IntervalTimerState.h"
#include "MA_DamageOverTimeRainPassiveEffect.generated.h"

class AMA_DamageOverTimeArcProjectile;
class UDamageType;

/**
 * 일정 간격으로 플레이어 주변 무작위 지점에 지속데미지 Arc 투사체를 발사하는 패시브 효과.
 * AddStack 시 Base 수치와 PlayerStat 수신 배율이 함께 누적된다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DamageOverTimeRainPassiveEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain", meta = (ToolTip = "지속 피해 비에 사용할 낙하 투사체 클래스입니다. 비어 있으면 투사체를 발사하지 않습니다."))
	TSubclassOf<AMA_DamageOverTimeArcProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Damage Type", meta = (ToolTip = "지속 피해 비가 생성하는 DamageOverTimeActor의 피해에 사용할 DamageType입니다. 비어 있으면 투사체 BP의 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "지속 피해 비 투사체 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 지속 피해 비 투사체 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "비가 떨어질 수 있는 범위와 투사체 사거리의 기본값입니다. 최종 범위 = BaseFireRange + Final Range * RangeReceiveMultiplier. 값이 클수록 더 넓은 영역에 지속 피해 지대를 만들 수 있습니다."))
	float BaseFireRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 비가 떨어질 수 있는 범위와 투사체 사거리에 더하는 배율입니다. 최종 범위 = BaseFireRange + Final Range * 이 값. Range가 높을수록 더 넓은 영역에 지속 피해 지대를 만들 수 있습니다."))
	float RangeReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "낙하 투사체 속도의 기본값입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * ProjectileSpeedReceiveMultiplier. 값이 클수록 목표 지점에 더 빨리 도착합니다."))
	float BaseProjectileSpeed = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileSpeed 스탯을 낙하 투사체 속도에 더하는 배율입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * 이 값. ProjectileSpeed가 높을수록 목표 지점에 더 빨리 도착합니다."))
	float ProjectileSpeedReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "낙하 투사체와 지속 피해 영역 크기의 기본값입니다. 최종 크기 = BaseScale + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 착탄 범위가 커집니다."))
	float BaseScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 낙하 투사체와 지속 피해 영역 크기에 더하는 배율입니다. 최종 크기 = BaseScale + Final ProjectileScale * 이 값. ProjectileScale이 높을수록 착탄 범위가 커집니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "낙하 투사체 관통 수의 기본값입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * PierceReceiveMultiplier). 값이 클수록 지속 피해 투사체가 더 많은 대상을 관통합니다."))
	int32 BasePierce = 99;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Pierce 스탯을 낙하 투사체 관통 수에 더하는 배율입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * 이 값)."))
	float PierceReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "한 번에 떨어지는 투사체 수의 기본값입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * ProjectileCountReceiveMultiplier). 값이 클수록 한 번에 더 많은 지점에 투사체를 떨어뜨립니다."))
	int32 BaseProjectileCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileCount 스탯을 한 번에 떨어지는 투사체 수에 더하는 배율입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * 이 값)."))
	float ProjectileCountReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ToolTip = "지속 피해 비 발사 간격의 기본값입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * AttackSpeedReceiveMultiplier). 값이 작을수록 지속 피해 투사체가 더 자주 떨어집니다."))
	float BaseFireInterval = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Rain|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "AttackSpeed 스탯으로 발사 간격을 줄이는 배율입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * 이 값). 공격속도가 높을수록 지속 피해 투사체가 더 자주 떨어집니다."))
	float AttackSpeedReceiveMultiplier = 0.f;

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

	void FireAtRandomLocation();
	FVector GetRandomTargetLocation() const;
	void RefreshFireTimer(bool bPreserveProgress);
	void HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats);
	FMAPlayerStatSet GetCurrentStats() const;
	float ComputeDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveFireRange(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveFireInterval(const FMAPlayerStatSet& Stats) const;
};
