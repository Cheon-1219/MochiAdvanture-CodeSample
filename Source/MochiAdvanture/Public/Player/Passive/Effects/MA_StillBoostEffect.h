#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_StillBoostEffect.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_StillBoostEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/**
	 * 정지 시 적용되는 버프 수치. 각 값은 배율로 처리된다 (예: 0.5 → 현재 수치의 50% 추가).
	 * ProjectileCountAdd / PierceAdd는 int32 제한으로 flat 값으로 처리된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost", meta = (ToolTip = "정지 상태가 유지되면 적용할 스탯 보정값입니다. 대부분 현재 스탯에 대한 배율로 처리되며, ProjectileCountAdd와 PierceAdd는 고정값으로 더합니다."))
	FMAStatModifier BoostModifier;

	/** 버프 발동에 필요한 정지 시간 (초). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost", meta = (ClampMin = "0.0", ToolTip = "Boost 발동에 필요한 정지 유지 시간입니다."))
	float StillDuration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost", meta = (ToolTip = "정지 Boost가 활성화된 동안 캐릭터에 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> BoostVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost|Message", meta = (ToolTip = "정지 Boost가 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost|Message", meta = (ToolTip = "정지 Boost 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor::White;

	/** 정지 Boost 발동/종료 시 화면 테두리에 표시할 HUD 연출 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StillBoost|HUD", meta = (ToolTip = "정지 Boost 발동/종료 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return true; }

private:
	void ActivateBoost();
	void DeactivateBoost();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveVFXComp;

	FMAStatModifier AppliedModifier;

	float StillTimer = 0.f;
	bool bIsBoostActive = false;

	static constexpr float StillSpeedThresholdSq = 100.f;
};
