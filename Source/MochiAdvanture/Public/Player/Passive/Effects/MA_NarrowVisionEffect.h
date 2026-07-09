#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_NarrowVisionEffect.generated.h"

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_NarrowVisionEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "NarrowVision", meta = (ToolTip = "효과 활성화 중 카메라 SpringArm 길이에 더할 값입니다. 음수면 카메라가 플레이어에게 가까워집니다."))
	float ArmLengthDelta = -200.f;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY()
	TObjectPtr<class UMA_CameraEffectComponent> CachedCameraEffectComponent;
};
