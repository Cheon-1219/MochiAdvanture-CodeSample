#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_HitSoulLossEffect.generated.h"

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_HitSoulLossEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 실제 피해를 받을 때 잃는 Soul 고정값. AddStack에서 누적된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitSoulLoss", meta = (ClampMin = "0", ToolTip = "실제 피해를 받을 때 잃는 Soul 고정값입니다. AddStack에서 누적됩니다."))
	int32 SoulLossAmount = 0;

	/** 실제 피해를 받아 Soul을 잃을 때 플레이어 위에 표시할 메시지. 비어 있으면 표시하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitSoulLoss", meta = (ToolTip = "실제 피해를 받아 Soul을 잃을 때 플레이어 위에 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText HitMessage;

	/** HitMessage 표시 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitSoulLoss", meta = (ToolTip = "Soul 손실 메시지의 표시 색상입니다."))
	FLinearColor HitMessageColor = FLinearColor::White;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	UFUNCTION()
	void OnCharacterTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                           AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;
};
