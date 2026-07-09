#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_EveryThirdAttackBoostEffect.generated.h"

struct FMAProjectileInitParams;
class AMA_CharacterBase;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * 매 N번째 실제 발사 공격을 강화하는 패시브 효과.
 * ProjectileCount가 여러 발이어도 CombatComponent::FireProjectile 1회 기준으로 한 번만 카운트한다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_EveryThirdAttackBoostEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 강화 발동 간격. 기본값 3이면 3번째, 6번째, 9번째 공격마다 발동한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost", meta = (ClampMin = "1", ToolTip = "강화 공격이 발동되는 공격 간격입니다. 3이면 3번째, 6번째, 9번째 실제 발사 공격마다 발동합니다."))
	int32 AttackInterval = 3;

	/**
	 * 발동 공격에 적용되는 수치.
	 * DamageAdd / ProjectileSpeedAdd / RangeAdd / SpreadAngleAdd / ProjectileScaleAdd는 현재 투사체 파라미터에 대한 배율이다.
	 * ProjectileCountAdd / PierceAdd는 flat 값으로 더한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost", meta = (ToolTip = "발동 공격에 적용할 스탯 보정값입니다. 대부분 현재 투사체 수치에 대한 배율로 처리되며, ProjectileCountAdd와 PierceAdd는 고정값으로 더합니다."))
	FMAStatModifier BoostModifier;

	/** 다음 공격이 강화 공격일 때 캐릭터에 붙여 표시할 VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost", meta = (ToolTip = "다음 공격이 강화 공격일 때 캐릭터에 붙여 표시할 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> ReadyVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost", meta = (ToolTip = "강화 공격 준비 VFX를 캐릭터 기준으로 이동시킬 위치 오프셋입니다."))
	FVector ReadyVFXOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost", meta = (ToolTip = "강화 공격 준비 VFX의 기본 크기입니다."))
	FVector ReadyVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost|Message", meta = (ToolTip = "다음 공격 강화가 준비될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost|Message", meta = (ToolTip = "다음 공격 강화 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor::White;

	/** 다음 공격 강화 준비/소모 시 화면 테두리에 표시할 HUD 연출 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EveryThirdAttackBoost|HUD", meta = (ToolTip = "다음 공격 강화 준비/소모 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle) override;

private:
	void ShowReadyVFX();
	void HideReadyVFX();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveReadyVFXComp;

	int32 AttackCount = 0;
};
