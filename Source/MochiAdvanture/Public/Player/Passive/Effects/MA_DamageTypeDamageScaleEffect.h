#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_DamageTypeDamageScaleEffect.generated.h"

class UDamageType;

/** 특정 DamageType 피해량을 영구적으로 증가시키는 세트/보상용 패시브. */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DamageTypeDamageScaleEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Type", meta = (ToolTip = "증가시킬 DamageType입니다. 예: LightningDamageType."))
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 0.5는 해당 DamageType 피해 +50%를 의미한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Type", meta = (ToolTip = "0.5는 해당 DamageType 피해 +50%를 의미합니다."))
	float DamageScale = 0.f;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AMA_CharacterBase> CachedCharacter;
};
