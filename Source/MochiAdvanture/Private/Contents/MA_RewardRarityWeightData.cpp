#include "Contents/MA_RewardRarityWeightData.h"

#if WITH_EDITOR
static void RefreshRewardRarityWeightDisplayTitles(TArray<FDepthRewardRarityWeightRule>& Rules)
{
	for (int32 i = 0; i < Rules.Num(); ++i)
	{
		FDepthRewardRarityWeightRule& Rule = Rules[i];
		Rule.Depth = i;
		Rule.DisplayTitle = FString::Printf(TEXT("Depth %d"), Rule.Depth);
	}
}

static void RefreshRoomTypeRewardRarityWeightDisplayTitles(TArray<FRoomTypeRewardRarityWeightRule>& Rules)
{
	const UEnum* RoomTypeEnum = StaticEnum<ERoomType>();
	for (FRoomTypeRewardRarityWeightRule& Rule : Rules)
	{
		const FString RoomTypeName = RoomTypeEnum
			? RoomTypeEnum->GetNameStringByValue(static_cast<int64>(Rule.RoomType))
			: TEXT("Unknown");
		Rule.DisplayTitle = FString::Printf(TEXT("%s Multiplier"), *RoomTypeName);
	}
}
#endif

bool UMA_RewardRarityWeightData::GetRarityWeightsForDepth(int32 Depth, TArray<FRarityWeightEntry>& OutWeights) const
{
	OutWeights.Reset();

	if (Rules.IsValidIndex(Depth) && !Rules[Depth].RarityWeights.IsEmpty())
	{
		OutWeights = Rules[Depth].RarityWeights;
		return true;
	}

	return false;
}

EMA_RewardRarity UMA_RewardRarityWeightData::PickRarityForDepth(int32 Depth) const
{
	TArray<FRarityWeightEntry> Weights;
	if (!GetRarityWeightsForDepth(Depth, Weights))
	{
		return EMA_RewardRarity::None;
	}

	float TotalWeight = 0.f;
	for (const FRarityWeightEntry& Entry : Weights)
	{
		if (Entry.Weight > 0.f)
		{
			TotalWeight += Entry.Weight;
		}
	}

	if (TotalWeight <= 0.f)
	{
		return EMA_RewardRarity::None;
	}

	float Rand = FMath::FRandRange(0.f, TotalWeight);
	for (const FRarityWeightEntry& Entry : Weights)
	{
		if (Entry.Weight <= 0.f)
		{
			continue;
		}

		Rand -= Entry.Weight;
		if (Rand <= 0.f)
		{
			return Entry.Rarity;
		}
	}

	return Weights.Last().Rarity;
}

bool UMA_RewardRarityWeightData::GetRarityWeightsForDepthAndRoomType(int32 Depth, ERoomType RoomType, TArray<FRarityWeightEntry>& OutWeights) const
{
	if (!GetRarityWeightsForDepth(Depth, OutWeights))
	{
		return false;
	}

	const FRoomTypeRewardRarityWeightRule* RoomTypeRule = RoomTypeRules.FindByPredicate([RoomType](const FRoomTypeRewardRarityWeightRule& Rule)
	{
		return Rule.RoomType == RoomType;
	});

	if (!RoomTypeRule)
	{
		return true;
	}

	for (FRarityWeightEntry& WeightEntry : OutWeights)
	{
		const FRarityWeightMultiplierEntry* MultiplierEntry = RoomTypeRule->RarityWeightMultipliers.FindByPredicate([&WeightEntry](const FRarityWeightMultiplierEntry& Entry)
		{
			return Entry.Rarity == WeightEntry.Rarity;
		});

		if (MultiplierEntry)
		{
			WeightEntry.Weight *= FMath::Max(0.f, MultiplierEntry->Multiplier);
		}
	}

	return true;
}

EMA_RewardRarity UMA_RewardRarityWeightData::PickRarityForDepthAndRoomType(int32 Depth, ERoomType RoomType) const
{
	TArray<FRarityWeightEntry> Weights;
	if (!GetRarityWeightsForDepthAndRoomType(Depth, RoomType, Weights))
	{
		return EMA_RewardRarity::None;
	}

	float TotalWeight = 0.f;
	for (const FRarityWeightEntry& Entry : Weights)
	{
		if (Entry.Weight > 0.f)
		{
			TotalWeight += Entry.Weight;
		}
	}

	if (TotalWeight <= 0.f)
	{
		return EMA_RewardRarity::None;
	}

	float Rand = FMath::FRandRange(0.f, TotalWeight);
	for (const FRarityWeightEntry& Entry : Weights)
	{
		if (Entry.Weight <= 0.f)
		{
			continue;
		}

		Rand -= Entry.Weight;
		if (Rand <= 0.f)
		{
			return Entry.Rarity;
		}
	}

	return Weights.Last().Rarity;
}

#if WITH_EDITOR
void UMA_RewardRarityWeightData::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshRewardRarityWeightDisplayTitles(Rules);
	RefreshRoomTypeRewardRarityWeightDisplayTitles(RoomTypeRules);
}

void UMA_RewardRarityWeightData::PostLoad()
{
	Super::PostLoad();
	RefreshRewardRarityWeightDisplayTitles(Rules);
	RefreshRoomTypeRewardRarityWeightDisplayTitles(RoomTypeRules);
}
#endif
