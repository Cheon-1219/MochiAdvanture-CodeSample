#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_KillBoostEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_KillBoostEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 적 처치 시 적용되는 버프 수치. 백분율 계열은 현재 FinalStats 기준으로 계산된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost", meta = (ToolTip = "적 처치 시 적용할 스탯 보정값입니다. 백분율 계열은 현재 FinalStats 기준으로 계산됩니다."))
	FMAStatModifier BoostModifier;

	/** 버프 지속 시간(초). 0이면 OnDeactivated까지 유지된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost", meta = (ClampMin = "0.0", ToolTip = "처치 Boost가 유지되는 시간입니다. 0이면 Effect가 비활성화될 때까지 유지됩니다."))
	float BoostDuration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost", meta = (ToolTip = "처치 Boost가 활성화된 동안 캐릭터에 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> BoostVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost|Message", meta = (ToolTip = "처치 Boost가 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost|Message", meta = (ToolTip = "처치 Boost 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor::White;

	/** 처치 Boost 발동/갱신/종료 시 화면 테두리에 표시할 HUD 연출 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KillBoost|HUD", meta = (ToolTip = "처치 Boost 발동/갱신/종료 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	UFUNCTION()
	void OnEnemyKilled();

	void ActivateBoost();
	void ExpireBoost();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveVFXComp;

	FTimerHandle BoostTimerHandle;

	FMAStatModifier AppliedModifier;
	bool bIsBoostActive = false;
};
