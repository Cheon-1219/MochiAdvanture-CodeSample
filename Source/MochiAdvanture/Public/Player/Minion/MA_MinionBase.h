#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_MinionBase.generated.h"

class AMA_CharacterBase;
class AMA_AICharacterBase;

/**
 * 플레이어 소환수 베이스 클래스.
 *
 * - 플레이어 주변 FollowOffset 위치를 부드럽게 추종한다 (Tick).
 * - FireAtNearestEnemy()로 DetectionRadius 내 가장 가까운 AI에게 투사체를 발사한다.
 * - 공격 트리거 방식은 서브클래스에서 정의한다 (InitializeMinion 오버라이드).
 * - 투사체 종류·스탯은 에디터(Blueprint)에서 설정한다.
 */
UCLASS(Abstract, BlueprintType, Blueprintable)
class MOCHIADVANTURE_API AMA_MinionBase : public AActor
{
	GENERATED_BODY()

public:
	AMA_MinionBase();

	virtual void Tick(float DeltaTime) override;

	/**
	 * 소환 직후 SummonEffect에서 호출.
	 * 베이스: 플레이어 레퍼런스 캐시.
	 * 서브클래스: Super 호출 후 공격 트리거 설정 (델리게이트 바인딩, 타이머 시작 등).
	 */
	virtual void InitializeMinion(AMA_CharacterBase* OwnerCharacter);

protected:
	/** DetectionRadius 내 가장 가까운 생존 AI를 향해 투사체를 발사. */
	void FireAtNearestEnemy();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedOwner;
	/**
	 * 발사할 투사체 클래스. Blueprint에서 지정.
	 * AMA_StraightProjectile 등 기존 투사체를 그대로 사용한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Projectile", meta = (ToolTip = "소환수가 발사할 투사체 클래스입니다. Blueprint에서 AMA_StraightProjectile 같은 기존 투사체를 지정합니다."))
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	/** 발사 투사체의 기본 데미지. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 소환수 투사체 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값. Damage가 높을수록 소환수 공격도 더 강해집니다."))
	float DamageReceiveMultiplier = 0.f;

	/** 발사 투사체의 속도 (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 속도의 기본값입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * ProjectileSpeedReceiveMultiplier. 값이 클수록 소환수 탄이 더 빠르게 날아갑니다."))
	float BaseProjectileSpeed = 1000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileSpeed 스탯을 소환수 투사체 속도에 더하는 배율입니다. 최종 속도 = BaseProjectileSpeed + Final ProjectileSpeed * 이 값. ProjectileSpeed가 높을수록 소환수 탄이 더 빠르게 날아갑니다."))
	float ProjectileSpeedReceiveMultiplier = 0.f;

	/** 발사 투사체의 최대 비행 거리 (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 사거리의 기본값입니다. 최종 사거리 = BaseRange + Final Range * RangeReceiveMultiplier. 값이 클수록 소환수 탄이 더 멀리 날아갑니다."))
	float BaseRange = 1500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 소환수 투사체 사거리에 더하는 배율입니다. 최종 사거리 = BaseRange + Final Range * 이 값. Range가 높을수록 소환수 탄이 더 멀리 날아갑니다."))
	float RangeReceiveMultiplier = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 크기의 기본값입니다. 최종 크기 = BaseScale + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 소환수 탄과 판정이 커집니다."))
	float BaseScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 소환수 투사체 크기에 더하는 배율입니다. 최종 크기 = BaseScale + Final ProjectileScale * 이 값. ProjectileScale이 높을수록 소환수 탄과 판정이 커집니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 관통 수의 기본값입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * PierceReceiveMultiplier). 값이 클수록 소환수 탄이 더 많은 대상을 관통합니다."))
	int32 BasePierce = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Pierce 스탯을 소환수 투사체 관통 수에 더하는 배율입니다. 최종 관통 = BasePierce + RoundToInt(Final Pierce * 이 값)."))
	float PierceReceiveMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 발사 수의 기본값입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * ProjectileCountReceiveMultiplier). 값이 클수록 한 번에 더 많은 탄을 발사합니다."))
	int32 BaseProjectileCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileCount 스탯을 소환수 발사 수에 더하는 배율입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Final ProjectileCount * 이 값)."))
	float ProjectileCountReceiveMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ToolTip = "소환수 투사체 분산각의 기본값입니다. 최종 분산각 = BaseSpreadAngle + Final SpreadAngle * SpreadAngleReceiveMultiplier. 값이 클수록 여러 탄이 더 넓게 퍼집니다."))
	float BaseSpreadAngle = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "SpreadAngle 스탯을 소환수 투사체 분산각에 더하는 배율입니다. 최종 분산각 = BaseSpreadAngle + Final SpreadAngle * 이 값."))
	float SpreadAngleReceiveMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "AttackSpeed 스탯으로 자동 공격형 소환수의 발사 간격을 줄이는 배율입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * 이 값). 공격속도가 높을수록 Philippus 같은 소환수가 더 자주 공격합니다."))
	float AttackSpeedReceiveMultiplier = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Projectile", meta = (ToolTip = "소환수 투사체가 피격 시 Projectile Effect를 발동할지 여부입니다."))
	bool bCanTriggerProjectileEffects = true;

	/**
	 * 적 탐색 반경 (cm).
	 * 이 범위 내 AI 중 가장 가까운 대상을 타겟으로 선택한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Detection", meta = (ToolTip = "소환수가 공격 대상을 찾는 탐색 반경입니다. 이 범위 안의 가장 가까운 생존 AI를 타겟으로 선택합니다."))
	float DetectionRadius = 1200.f;

	/**
	 * 플레이어 기준 상대 위치 오프셋.
	 * X = 전방, Y = 우측, Z = 상하.
	 * Tick마다 이 오프셋 위치로 부드럽게 이동한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Follow", meta = (ToolTip = "플레이어 기준 소환수가 따라다닐 상대 위치 오프셋입니다. X는 전방, Y는 우측, Z는 상하 방향입니다."))
	FVector FollowOffset = FVector(-50.f, 80.f, 0.f);

	/** 플레이어 추종 보간 속도. 클수록 빠르게 따라붙는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion|Follow", meta = (ToolTip = "플레이어를 따라갈 때 사용하는 보간 속도입니다. 값이 클수록 빠르게 따라붙습니다."))
	float FollowInterpSpeed = 8.f;

	/** 소환수 외형 메시. Blueprint에서 할당. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minion|Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	FMAPlayerStatSet GetCurrentOwnerStats() const;
	float ComputeEffectiveDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveRange(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const;
	int32 ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveSpreadAngle(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveFireInterval(float BaseInterval, const FMAPlayerStatSet& Stats) const;
};
