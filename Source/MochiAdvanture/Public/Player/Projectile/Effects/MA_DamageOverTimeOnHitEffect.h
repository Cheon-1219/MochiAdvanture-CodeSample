#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "TimerManager.h"
#include "MA_DamageOverTimeOnHitEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UDamageType;
class UWorld;
class AController;
class APawn;

struct FMADamageOverTimeOnHitState
{
	FTimerHandle TickTimerHandle;
	FTimerHandle ExpireTimerHandle;
	TWeakObjectPtr<UWorld> TimerWorld;
	TWeakObjectPtr<AController> Controller;
	TWeakObjectPtr<APawn> InstigatorPawn;
	TWeakObjectPtr<AActor> DamageCauser;
	TWeakObjectPtr<UNiagaraComponent> VFXComp;
	float DamagePerTick = 0.f;
};

/**
 * Player Direct Projectile에 직접 맞은 대상에게 지속 피해 상태를 부여하는 Projectile Effect.
 * DamageTypeClass가 있으면 틱 피해 직전에 Instigator PlayerState의 DamageType 배율을 적용한다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DamageOverTimeOnHitEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	UMA_DamageOverTimeOnHitEffect();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Stat Receive", meta = (ToolTip = "지속 피해 틱 데미지의 기본값입니다. 최종 틱 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Damage를 지속 피해 틱 데미지에 더하는 배율입니다. 최종 틱 데미지 = BaseDamage + Source Damage * 이 값."))
	float DamageReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Damage", meta = (ToolTip = "지속 피해 틱 간격입니다. AddStack에서 누적됩니다."))
	float DamageInterval = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Damage", meta = (ClampMin = "0.0", ToolTip = "지속 피해 유지 시간입니다. 0이면 타이머로 만료되지 않습니다."))
	float Duration = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Damage", meta = (ToolTip = "지속 피해에 사용할 DamageType입니다. Flame이면 Flame DamageType 배율을 받습니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|Damage", meta = (ToolTip = "처음 상태가 부여될 때 즉시 1틱 피해를 적용합니다. 같은 대상에게 다시 적중해 갱신되는 경우에는 즉시 틱을 적용하지 않습니다."))
	bool bApplyInitialTick = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|VFX", meta = (ToolTip = "지속 피해가 유지되는 동안 대상에게 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> DamageOverTimeVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Over Time On Hit|VFX", meta = (ClampMin = "0.0", ToolTip = "지속 피해 VFX 기본 크기입니다. AddStack에서 누적됩니다."))
	FVector DamageOverTimeVFXScale = FVector::OneVector;

	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void BeginDestroy() override;

private:
	float ComputeDamagePerTick(const FMAProjectileEventInfo& Info) const;
	void ApplyDamageOverTime(AActor* Target, const FMAEffectCascadeSource& Source, float DamagePerTick);
	void RefreshDamageOverTime(TWeakObjectPtr<AActor> TargetKey, const FMAEffectCascadeSource& Source, float DamagePerTick);
	void StartDamageOverTime(AActor* Target, const FMAEffectCascadeSource& Source, float DamagePerTick);
	void RestartTickTimer(TWeakObjectPtr<AActor> TargetKey, FMADamageOverTimeOnHitState& State);
	void RestartExpireTimer(TWeakObjectPtr<AActor> TargetKey, FMADamageOverTimeOnHitState& State);
	void ApplyDamageTick(TWeakObjectPtr<AActor> TargetKey);
	void RemoveDamageOverTime(TWeakObjectPtr<AActor> TargetKey);
	void ClearAllDamageOverTime();
	bool CanDamageTarget(AActor* Target) const;
	void SpawnVFXIfNeeded(AActor* Target, FMADamageOverTimeOnHitState& State);

	TMap<TWeakObjectPtr<AActor>, FMADamageOverTimeOnHitState> BurningTargets;
};
