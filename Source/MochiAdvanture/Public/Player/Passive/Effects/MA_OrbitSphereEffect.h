#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_OrbitSphereEffect.generated.h"

class AMA_OrbitSphereActor;
class AMA_PlayerStateBase;
class UDamageType;
struct FMAPlayerStatSet;

/**
 * 플레이어 주위를 공전하는 구체들을 생성하는 패시브 효과.
 * 구체에 닿은 적에게 BaseDamage + PlayerState Damage × DamageReceiveMultiplier를 ApplyPointDamage로 적용한다.
 * 히트 쿨다운은 BaseOrbitSpeed에 반비례해 자동 조정된다 (빠를수록 쿨다운 단축).
 *
 * AddStack 시 Base 수치와 PlayerStat 수신 배율이 함께 누적된다.
 *
 * 에디터 설정:
 *   SphereActorClass - 스폰할 구체 액터 클래스 (nullptr이면 AMA_OrbitSphereActor 기본 클래스 사용)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_OrbitSphereEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 동시에 공전하는 기본 구체 수. AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ToolTip = "공전 구체 수의 기본값입니다. 최종 구체 수 = BaseSphereCount + RoundToInt(Final ProjectileCount * ProjectileCountReceiveMultiplier). 값이 클수록 동시에 도는 구체가 많아집니다."))
	int32 BaseSphereCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileCount 스탯을 공전 구체 수에 더하는 배율입니다. 최종 구체 수 = BaseSphereCount + RoundToInt(Final ProjectileCount * 이 값)."))
	float ProjectileCountReceiveMultiplier = 1.f;

	/** 초당 회전 각도 (도/초). AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ToolTip = "구체 공전 속도의 기본값입니다. 최종 공전 속도 = BaseOrbitSpeed + Final AttackSpeed * AttackSpeedReceiveMultiplier. 값이 클수록 구체가 더 빨리 돌아 같은 적을 더 자주 칩니다."))
	float BaseOrbitSpeed = 90.f;

	/** PlayerState AttackSpeed를 공전 속도에 더하는 배율. 0이면 AttackSpeed를 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "AttackSpeed 스탯을 구체 공전 속도에 더하는 배율입니다. 최종 공전 속도 = BaseOrbitSpeed + Final AttackSpeed * 이 값. 공격속도가 높을수록 구체가 더 빨리 돌아 같은 적을 더 자주 칩니다."))
	float AttackSpeedReceiveMultiplier = 0.f;

	/** 플레이어 중심에서 구체까지의 공전 반지름 (cm). AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ToolTip = "구체 공전 반지름의 기본값입니다. 최종 공전 반지름 = BaseOrbitRadius + Final Range * RangeReceiveMultiplier. 값이 클수록 구체가 플레이어 주변 더 바깥쪽을 돕니다."))
	float BaseOrbitRadius = 150.f;

	/** PlayerState Range를 공전 반지름에 더하는 배율. 0이면 Range를 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 구체 공전 반지름에 더하는 배율입니다. 최종 공전 반지름 = BaseOrbitRadius + Final Range * 이 값. Range가 높을수록 구체가 플레이어 주변 더 바깥쪽을 돕니다."))
	float RangeReceiveMultiplier = 0.f;

	/** PlayerState Damage 스탯에 곱해지는 배율. AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ToolTip = "구체 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 구체 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.0f;

	/**
	 * 기준 BaseOrbitSpeed(90도/초)에서의 타겟별 히트 쿨다운 (초).
	 * 실제 쿨다운 = BaseHitCooldown * (90 / EffectiveOrbitSpeed). AddStack마다 누적.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere", meta = (ClampMin = "0.0", ToolTip = "기준 공전 속도에서 같은 대상에게 다시 피해를 줄 수 있기까지의 기본 쿨다운입니다. 실제 쿨다운은 공전 속도가 빠를수록 짧아집니다."))
	float BaseHitCooldown = 1.0f;

	/** 구체 크기 배율. 콜리전 반지름과 메시 스케일 모두에 적용된다. AddStack마다 누적. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ToolTip = "구체 크기의 기본값입니다. 최종 구체 크기 = BaseSphereScale + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 구체와 충돌 판정이 커집니다."))
	float BaseSphereScale = 1.0f;

	/** PlayerState ProjectileScale을 구체 크기에 더하는 배율. 0이면 ProjectileScale을 받지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 구체 크기에 더하는 배율입니다. 최종 구체 크기 = BaseSphereScale + Final ProjectileScale * 이 값. ProjectileScale이 높을수록 구체와 충돌 판정이 커집니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere", meta = (ToolTip = "공전 구체가 적중 시 Projectile Effect를 발동할지 여부입니다."))
	bool bCanTriggerProjectileEffects = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere|Damage Type", meta = (ToolTip = "공전 구체 피해에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 스폰할 구체 액터 클래스. nullptr이면 AMA_OrbitSphereActor 기본 클래스를 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OrbitSphere", meta = (ToolTip = "스폰할 공전 구체 액터 클래스입니다. 비어 있으면 기본 AMA_OrbitSphereActor 클래스를 사용합니다."))
	TSubclassOf<AMA_OrbitSphereActor> SphereActorClass;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return true; }

private:
	void SpawnSpheres();
	void RespawnSpheres();
	void RefreshSphereDamage();
	void RefreshSphereStats();
	void HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats);

	float ComputeEffectiveCooldown() const;
	float ComputeEffectiveOrbitSpeed() const;
	float ComputeEffectiveOrbitRadius() const;
	float ComputeEffectiveSphereScale() const;
	float ComputeDamage() const;
	int32 ComputeEffectiveSphereCount() const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> CachedPlayerState;

	UPROPERTY()
	TArray<TObjectPtr<AMA_OrbitSphereActor>> SpawnedSpheres;

	FMAPlayerStatSet CurrentFinalStats;
	float CurrentAngle = 0.f;
};
