#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/MA_CharacterBase.h"
#include "MA_LowHPBoostEffect.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_LowHPBoostEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 피격 시 적용되는 버프 수치. 각 값은 배율로 처리된다 (예: 0.5 → 현재 수치의 50% 추가). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost", meta = (ToolTip = "체력이 기준 이하일 때 적용할 스탯 보정값입니다. 대부분 현재 스탯에 대한 배율로 처리됩니다."))
	FMAStatModifier BoostModifier;

	/** HP 비율이 이 값 이하일 때 버프가 발동된다 (0.0 ~ 1.0). AddStack에서 누적된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "HP 비율이 이 값 이하가 되면 Boost가 발동됩니다. 0.3이면 현재 HP가 최대 HP의 30% 이하일 때 발동합니다."))
	float LowHPThreshold = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost", meta = (ToolTip = "저체력 Boost가 활성화된 동안 캐릭터에 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> BoostVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost|Message", meta = (ToolTip = "저체력 Boost가 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost|Message", meta = (ToolTip = "저체력 Boost 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor::White;

	/** 저체력 Boost 발동/종료 시 화면 테두리에 표시할 HUD 연출 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LowHPBoost|HUD", meta = (ToolTip = "저체력 Boost 발동/종료 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	UFUNCTION()
	void OnRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats);

	void ActivateBoost();
	void ExpireBoost();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveVFXComp;

	FMAStatModifier AppliedModifier;
	bool bIsBoostActive = false;
};
