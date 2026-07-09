#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_RoomEntryHealEffect.generated.h"

class AMA_CharacterBase;
class AMA_RunGameMode;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_RoomEntryHealEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 방 입장마다 회복할 고정 체력. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Heal|Stat Receive", meta = (ToolTip = "방 입장 회복량의 기본값입니다. 최종 요청 회복량 = BaseHealAmount + Runtime MaxHealth * MaxHealthReceiveMultiplier. MaxHealthReceiveMultiplier가 0이어도 이 값만큼 회복을 요청합니다."))
	float BaseHealAmount = 0.f;

	/** 방 입장마다 최대 체력에 비례해 회복할 비율. 0.1이면 MaxHealth의 10%를 회복한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Heal|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "MaxHealth 스탯을 방 입장 회복량에 더하는 배율입니다. 최종 요청 회복량 = BaseHealAmount + Runtime MaxHealth * 이 값."))
	float MaxHealthReceiveMultiplier = 0.f;

	/** 실제 회복이 발생했을 때 표시할 메시지. 비어 있으면 표시하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Heal", meta = (ToolTip = "실제 회복이 발생했을 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText HealMessage;

	/** 회복 메시지 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Heal", meta = (ToolTip = "회복 메시지의 표시 색상입니다."))
	FLinearColor MessageColor = FLinearColor::Green;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UFUNCTION()
	void HandleRoomTransitionFinished(FName LoadedLevelName);

	void ApplyRoomEntryHeal();

	FTimerHandle RoomEntryHealTimerHandle;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<AMA_RunGameMode> CachedRunGameMode;
};
