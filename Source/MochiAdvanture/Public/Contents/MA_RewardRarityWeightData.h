#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RewardRarityWeightData.generated.h"

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FDepthRewardRarityWeightRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString DisplayTitle;

	UPROPERTY(BlueprintReadOnly)
	int32 Depth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (TitleProperty = "Rarity"))
	TArray<FRarityWeightEntry> RarityWeights;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FRarityWeightMultiplierEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EMA_RewardRarity Rarity = EMA_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float Multiplier = 1.0f;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FRoomTypeRewardRarityWeightRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	ERoomType RoomType = ERoomType::Combat;

	/** Depth 기본 확률에 곱할 RoomType별 보정값. 기본 확률에 없는 희귀도는 새로 추가하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (TitleProperty = "Rarity"))
	TArray<FRarityWeightMultiplierEntry> RarityWeightMultipliers;
};

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RewardRarityWeightData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	bool GetRarityWeightsForDepth(int32 Depth, TArray<FRarityWeightEntry>& OutWeights) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	EMA_RewardRarity PickRarityForDepth(int32 Depth) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	bool GetRarityWeightsForDepthAndRoomType(int32 Depth, ERoomType RoomType, TArray<FRarityWeightEntry>& OutWeights) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	EMA_RewardRarity PickRarityForDepthAndRoomType(int32 Depth, ERoomType RoomType) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (TitleProperty = "DisplayTitle"))
	TArray<FDepthRewardRarityWeightRule> Rules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (TitleProperty = "DisplayTitle"))
	TArray<FRoomTypeRewardRarityWeightRule> RoomTypeRules;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
