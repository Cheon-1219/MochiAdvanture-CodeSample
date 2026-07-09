#pragma once

#include "CoreMinimal.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "MA_RollDodgeSkill.generated.h"

class UAnimMontage;

/**
 * 기존 구르기 Dodge 구현.
 * 이동 입력 방향을 8방향 몽타주로 변환하고 루트모션 방향을 MovementComponent에 전달한다.
 */
UCLASS(Blueprintable)
class MOCHIADVANTURE_API UMA_RollDodgeSkill : public UMA_DodgeSkill
{
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) const override;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	TMap<EDodgeDirection, TObjectPtr<UAnimMontage>> DodgeMontages;

private:
	EDodgeDirection ComputeDodgeDirection(const AMA_CharacterBase* Character, FVector DodgeWorldDir) const;
	UAnimMontage* FindDodgeMontage(EDodgeDirection Direction) const;
};
