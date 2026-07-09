#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Utility/MA_DamageTargetPolicy.h"
#include "Utility/MA_IntervalTimerState.h"
#include "MA_DamageOverTimeTrailPassiveEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UDamageType;

USTRUCT()
struct FMADamageOverTimeTrailArea
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	float Radius = 0.f;

	UPROPERTY()
	float Damage = 0.f;

	UPROPERTY()
	float ExpireTimeSeconds = 0.f;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> VFXComponent = nullptr;
};

/**
 * 활성 중 일정 시간마다 플레이어 위치에 지속 피해 장판을 남기는 패시브 효과.
 * 데미지는 패시브가 중앙에서 처리하므로 장판끼리 겹쳐도 같은 대상에게 한 번만 틱 데미지를 준다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DamageOverTimeTrailPassiveEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Damage Type", meta = (ToolTip = "지속 피해 장판 데미지에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Damage", meta = (ToolTip = "지속 피해 장판 틱 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Damage", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 지속 피해 장판 틱 데미지에 더하는 배율입니다."))
	float DamageReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Damage", meta = (ToolTip = "장판 안 대상에게 데미지를 주는 틱 간격입니다."))
	float DamageInterval = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Area", meta = (ToolTip = "지속 피해 장판 반경의 기본값입니다. 최종 반경 = BaseRadius + Final ProjectileScale * ProjectileScaleReceiveMultiplier."))
	float BaseRadius = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Area", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 장판 반경에 더하는 배율입니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Area", meta = (ClampMin = "0.0", ToolTip = "각 장판이 유지되는 시간입니다. SpawnInterval보다 길면 이동 경로에 독 흔적이 이어집니다."))
	float Duration = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Spawn", meta = (ToolTip = "장판 생성 간격의 기본값입니다."))
	float SpawnInterval = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Spawn", meta = (ToolTip = "장판 스폰 위치를 플레이어 아래 지면으로 보정할지 여부입니다."))
	bool bProjectToGround = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Spawn", meta = (ToolTip = "지면 보정 후 장판 위치에 더할 Z 오프셋입니다."))
	float GroundZOffset = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Spawn", meta = (ClampMin = "0.0", ToolTip = "지면 보정 라인트레이스 시작점의 위쪽 오프셋입니다."))
	float GroundTraceUpDistance = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Spawn", meta = (ClampMin = "0.0", ToolTip = "지면 보정 라인트레이스 아래쪽 거리입니다."))
	float GroundTraceDownDistance = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Target", meta = (ToolTip = "장판이 피해를 줄 대상 정책입니다. 기본값은 플레이어 투사체와 같은 적/DamageableObject 대상입니다."))
	EMADamageTargetPolicy TargetPolicy = EMADamageTargetPolicy::PlayerProjectileTargets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Performance", meta = (ClampMin = "1", ToolTip = "동시에 유지할 최대 독 흔적 수입니다. 초과하면 가장 오래된 흔적부터 제거합니다."))
	int32 MaxActiveAreas = 64;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|VFX", meta = (ToolTip = "독 흔적 위치에 표시할 Niagara VFX입니다. 비어 있으면 데미지만 처리합니다."))
	TObjectPtr<UNiagaraSystem> TrailVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|VFX", meta = (ToolTip = "독 흔적 VFX의 기본 크기입니다."))
	FVector TrailVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|VFX", meta = (ToolTip = "켜면 장판 반경이 BaseRadius보다 커질 때 VFX도 같은 비율로 키웁니다."))
	bool bScaleVFXWithRadius = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Debug", meta = (ToolTip = "켜면 활성 독 흔적의 실제 데미지 반경을 디버그 구체로 표시합니다."))
	bool bDrawDebugAreas = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Debug", meta = (ToolTip = "디버그 구체 색상입니다."))
	FColor DebugAreaColor = FColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time Trail|Debug", meta = (ToolTip = "디버그 구체 선 두께입니다."))
	float DebugLineThickness = 2.f;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> CachedPlayerState;

	FTimerHandle SpawnTimerHandle;
	FTimerHandle DamageTickTimerHandle;
	FMAIntervalTimerState SpawnIntervalTimerState;

	void AddTrailArea();
	void ApplyDamageTick();
	void RefreshSpawnTimer(bool bPreserveProgress);
	void RefreshDamageTickTimer();
	FVector ResolveSpawnLocation() const;
	void RemoveExpiredAreas();
	void TrimActiveAreasToLimit();
	void ReleaseAreaVFX(FMADamageOverTimeTrailArea& Area) const;
	void DrawDebugAreas() const;
	TArray<AActor*> FindCandidateTargets() const;
	bool IsTargetInsideArea(AActor* Target, const FMADamageOverTimeTrailArea& Area) const;
	float GetTargetCollisionRadius(AActor* Target) const;
	bool IsValidDamageTarget(AActor* Target) const;
	FMAPlayerStatSet GetCurrentStats() const;
	float ComputeDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveSpawnInterval() const;
	FVector ComputeEffectiveVFXScale(float EffectiveRadius) const;

	UPROPERTY()
	TArray<FMADamageOverTimeTrailArea> ActiveAreas;
};
