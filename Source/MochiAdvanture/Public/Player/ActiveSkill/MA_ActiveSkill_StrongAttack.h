#pragma once

#include "CoreMinimal.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/Components/MA_CombatComponent.h"
#include "MA_ActiveSkill_StrongAttack.generated.h"

class UAnimInstance;
class UAnimMontage;

/**
 * 기존 공격 발사 경로를 재사용하는 강공격 ActiveSkill.
 * 몽타주 안의 AnimNotify_FireProjectile이 FireProjectile을 호출하면,
 * 예약된 1회성 보정값이 해당 발사에만 적용된다.
 */
UCLASS(Blueprintable)
class MOCHIADVANTURE_API UMA_ActiveSkill_StrongAttack : public UMA_ActiveSkill
{
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) const override;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|StrongAttack",
		meta = (ToolTip = "스킬 사용 시 재생할 공격 몽타주 목록입니다. 선택된 몽타주 안에 AnimNotify_FireProjectile이 있어야 실제 발사가 일어납니다."))
	TArray<TObjectPtr<UAnimMontage>> AttackMontages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|StrongAttack",
		meta = (ToolTip = "다음 1회 발사에만 적용할 투사체 보정값입니다. 데미지, 속도, 사거리, 크기, 개수, 관통 수 등을 강공격용으로 조정합니다."))
	FMAProjectileFireOneShotModifier ProjectileModifier;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|StrongAttack",
		meta = (ClampMin = "0.0", ToolTip = "현재 공격 속도에 추가로 곱할 몽타주 재생 속도 배율입니다. 1이면 공격 속도만 반영합니다."))
	float MontagePlayRateMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|StrongAttack",
		meta = (ToolTip = "켜면 현재 공격 스타일이 차지 공격일 때 이 스킬을 사용할 수 없습니다. 강공격은 일반 발사 경로를 재사용하므로 기본값은 켜져 있습니다."))
	bool bFailIfCurrentAttackStyleIsCharge = true;

private:
	UFUNCTION()
	void HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UAnimMontage* SelectMontage() const;
	float ResolveMontagePlayRate(const AMA_CharacterBase* Character) const;
	void ClearPendingProjectileModifier();

	UPROPERTY(Transient)
	TWeakObjectPtr<UMA_CombatComponent> PendingModifierCombatComponent;

	UPROPERTY(Transient)
	TWeakObjectPtr<UAnimInstance> PendingAnimInstance;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PendingModifierMontage;
};
