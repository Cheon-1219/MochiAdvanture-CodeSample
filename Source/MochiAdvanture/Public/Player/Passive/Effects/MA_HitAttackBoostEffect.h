#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_HitAttackBoostEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UDamageType;
struct FMAProjectileInitParams;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_HitAttackBoostEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** Stat bonus applied to the next attack after taking actual damage. Most fields are ratios of current projectile params. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost", meta = (ToolTip = "피격 후 다음 공격에 적용할 스탯 보정값입니다. 대부분 현재 투사체 수치에 대한 배율로 처리되며, ProjectileCountAdd와 PierceAdd는 고정값으로 더합니다."))
	FMAStatModifier BoostModifier;

	/** Max time to wait for the next attack. If 0, the boost stays until an attack is fired. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost", meta = (ClampMin = "0.0", ToolTip = "피격 후 강화 공격을 기다리는 최대 시간입니다. 0이면 다음 공격이 발사될 때까지 유지됩니다."))
	float MaxWaitDuration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost", meta = (ToolTip = "피격 후 다음 공격 강화가 준비된 동안 캐릭터에 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> BoostVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost", meta = (ToolTip = "강화 준비 VFX를 캐릭터 기준으로 이동시킬 위치 오프셋입니다."))
	FVector BoostVFXOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost", meta = (ToolTip = "강화 준비 VFX의 기본 크기입니다."))
	FVector BoostVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost|Message", meta = (ToolTip = "피격 후 다음 공격 강화가 준비될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost|Message", meta = (ToolTip = "피격 후 다음 공격 강화 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor::White;

	/** 피격 후 다음 공격 Boost 준비/갱신/소모 시 화면 테두리에 표시할 HUD 연출 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAttackBoost|HUD", meta = (ToolTip = "피격 후 다음 공격 Boost 준비/갱신/소모 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }
	virtual void ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle) override;

	bool ConsumeBoost(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle);

private:
	UFUNCTION()
	void OnCharacterTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                           AController* InstigatedBy, AActor* DamageCauser);

	void ActivateBoost();
	void ExpireBoost();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveVFXComp;

	FTimerHandle BoostTimerHandle;
	bool bIsBoostActive = false;
};
