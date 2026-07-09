#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "TimerManager.h"
#include "MA_MarkDamageEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UDamageType;
class UWorld;

struct FMAMarkDamageState
{
	FTimerHandle ExpireTimerHandle;
	TWeakObjectPtr<UWorld> TimerWorld;
	TWeakObjectPtr<UNiagaraComponent> MarkVFXComp;
};

/**
 * Marks an enemy on first hit. Hitting the marked enemy again consumes the mark
 * and applies bonus damage from base damage plus source damage multiplier.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_MarkDamageEffect : public UMA_ProjectileEffect
{
	GENERATED_BODY()

public:
	/** How long the mark remains. 0 means the mark does not expire by timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ClampMin = "0.0", ToolTip = "표식이 유지되는 시간입니다. 0이면 타이머로 만료되지 않습니다."))
	float MarkDuration = 3.f;

	/** Base bonus damage applied when a marked target is hit again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ClampMin = "0.0", ToolTip = "표식 대상을 다시 맞혔을 때 추가로 적용할 기본 데미지입니다. 최종 데미지 = DamageAmount + Source Damage * DamageReceiveMultiplier."))
	float DamageAmount = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ClampMin = "0.0", ToolTip = "Source Damage를 표식 소비 데미지에 더하는 배율입니다. 최종 데미지 = DamageAmount + Source Damage * 이 값."))
	float DamageReceiveMultiplier = 0.f;

	/** DamageType used for consumed mark damage. Empty means default DamageType. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ToolTip = "표식 소비 데미지에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	/** Optional VFX attached to the marked target while the mark is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ToolTip = "표식이 유지되는 동안 대상에게 붙일 Niagara VFX입니다. 비어 있으면 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> MarkVFX = nullptr;

	/** 표식 유지 VFX 기본 크기. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ClampMin = "0.0", ToolTip = "표식 유지 VFX의 기본 크기입니다."))
	FVector MarkVFXScale = FVector::OneVector;

	/** Optional VFX spawned when the mark is consumed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ToolTip = "표식이 소모될 때 스폰할 Niagara VFX입니다. 비어 있으면 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> TriggerVFX = nullptr;

	/** 표식 발동 VFX 기본 크기. AddStack에서 누적된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MarkDamage", meta = (ClampMin = "0.0", ToolTip = "표식 발동 VFX의 기본 크기입니다. AddStack에서 누적됩니다."))
	FVector TriggerVFXScale = FVector::OneVector;

	virtual void OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context) override;
	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void BeginDestroy() override;

private:
	void AddMark(AActor* Target, const FMAEffectCascadeSource& Source);
	void ConsumeMark(AActor* Target, const FVector& Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source);
	void RemoveMark(TWeakObjectPtr<AActor> Target);
	void ClearAllMarks();

	TMap<TWeakObjectPtr<AActor>, FMAMarkDamageState> MarkedTargets;
};
