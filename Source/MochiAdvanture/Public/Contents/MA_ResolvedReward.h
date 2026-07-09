#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Room/MA_RoomRewardActor.h"
#include "MA_ResolvedReward.generated.h"

class UMA_ActiveSkill;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_ResolvedReward
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TSubclassOf<AMA_RoomRewardActor> RewardClass = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	FMA_RewardItemInfo RewardInfo;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TMap<FGameplayTag, int32> EffectTokens;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TMap<FGameplayTag, int32> SetTokens;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	EMA_RewardRarity RolledRarity = EMA_RewardRarity::None;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	EMA_RewardItemType RewardType = EMA_RewardItemType::Passive;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	TSubclassOf<UMA_ActiveSkill> ActiveSkillClass = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 SelectedRandomSetTokenGroupIndex = INDEX_NONE;

	bool IsValid() const
	{
		return RewardClass != nullptr;
	}
};
