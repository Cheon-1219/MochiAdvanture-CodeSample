#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_RoomEntryStatModifierEffect.generated.h"

class AMA_CharacterBase;
class AMA_RunGameMode;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_RoomEntryStatModifierEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 방 입장마다 이 값들 중 0이 아닌 스탯 하나를 랜덤 선택해 고정값으로 적용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Stat", meta = (ToolTip = "방 입장마다 이 값들 중 0이 아닌 스탯 하나를 랜덤 선택해 고정값으로 적용합니다."))
	FMAStatModifier StatModifierCandidates;

	/** 스탯 증가/감소 메시지 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Entry Stat", meta = (ToolTip = "스탯 증가 또는 감소 메시지의 표시 색상입니다."))
	FLinearColor MessageColor = FLinearColor::White;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UFUNCTION()
	void HandleRoomTransitionFinished(FName LoadedLevelName);

	void ApplyRandomStatModifier();

	FTimerHandle RoomEntryApplyTimerHandle;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<AMA_RunGameMode> CachedRunGameMode;
};
