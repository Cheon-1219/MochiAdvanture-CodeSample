#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_BaseNPC.h"
#include "MA_PenitentNPC.generated.h"

UCLASS()
class MOCHIADVANTURE_API AMA_PenitentNPC : public AMA_BaseNPC
{
	GENERATED_BODY()

public:
	AMA_PenitentNPC();

	/**
	 * 고정 HP를 소모하여 고정 Soul을 획득.
	 * HP가 0 이하로 떨어지면 사망 처리됨.
	 */
	bool TryHPToSoul();

	/** UI 미리보기용: 소모될 HP 고정값 반환. */
	UFUNCTION(BlueprintPure, Category = "NPC")
	float GetHPCost() const { return HPCost; }

	/** UI 미리보기용: 획득할 Soul 고정값 반환. */
	UFUNCTION(BlueprintPure, Category = "NPC")
	int32 GetSoulGain() const { return SoulGain; }

protected:
	/** 소모할 HP 고정값. */
	UPROPERTY(EditDefaultsOnly, Category = "NPC", meta = (ClampMin = "0.0"))
	float HPCost = 50.f;

	/** 획득할 Soul 고정값. */
	UPROPERTY(EditDefaultsOnly, Category = "NPC", meta = (ClampMin = "0"))
	int32 SoulGain = 30;
};
