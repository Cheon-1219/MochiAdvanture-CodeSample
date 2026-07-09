#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_DodgeAfterExplosionEffect.generated.h"

class UDamageType;
class UNiagaraComponent;
class UNiagaraSystem;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DodgeAfterExplosionEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ClampMin = "0.0", ToolTip = "회피 입력 후 폭발이 발생하기까지의 지연 시간입니다."))
	float Delay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion|Stat Receive", meta = (ToolTip = "회피 후 폭발 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 회피 후 폭발 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion|Stat Receive", meta = (ToolTip = "회피 후 폭발 반경의 기본값입니다. 최종 폭발 반경 = BaseRadius + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 폭발이 더 넓게 닿습니다."))
	float BaseRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 회피 후 폭발 반경에 더하는 배율입니다. 최종 폭발 반경 = BaseRadius + Final ProjectileScale * 이 값. 투사체 크기가 높을수록 회피 후 폭발이 더 넓게 닿습니다."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "폭발 전 위치에 미리 표시할 Niagara VFX입니다. 비어 있으면 사전 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> PreExplosionVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "폭발 전 VFX의 기본 크기입니다."))
	FVector PreExplosionVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "폭발이 발생할 때 스폰할 Niagara VFX입니다. 비어 있으면 폭발 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> ExplosionVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "폭발 VFX의 기본 크기입니다."))
	FVector ExplosionVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "회피 후 폭발 데미지가 Projectile Effect를 추가로 발동할지 여부입니다."))
	bool bCanTriggerProjectileEffects = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterExplosion", meta = (ToolTip = "회피 후 폭발 데미지에 사용할 DamageType 클래스입니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	UFUNCTION()
	void OnDodgeStarted();

	void Explode(int32 ExplosionId, FVector Location);
	float ComputeBaseDamage() const;
	float ComputeEffectiveRadius() const;
	UNiagaraComponent* SpawnPreExplosionVFX(FVector Location) const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TMap<int32, TObjectPtr<UNiagaraComponent>> PendingPreExplosionVFX;

	TMap<int32, FTimerHandle> PendingTimers;
	int32 NextExplosionId = 1;
};
