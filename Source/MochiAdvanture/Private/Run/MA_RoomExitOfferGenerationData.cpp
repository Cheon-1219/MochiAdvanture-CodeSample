#include "Run/MA_RoomExitOfferGenerationData.h"

namespace
{
FMA_RoomExitOfferTypeRule MakeExitOfferRule(
	ERoomType RoomType,
	float Weight,
	bool bUseRewardThemeToken,
	int32 MinOffersPerRegion,
	int32 MaxOffersPerRegion,
	TArray<int32> FixedOfferDepths = TArray<int32>())
{
	FMA_RoomExitOfferTypeRule Rule;
	Rule.RoomType = RoomType;
	Rule.Weight = Weight;
	Rule.bUseRewardThemeToken = bUseRewardThemeToken;
	Rule.MinOffersPerRegion = MinOffersPerRegion;
	Rule.MaxOffersPerRegion = MaxOffersPerRegion;
	Rule.FixedOfferDepths = MoveTemp(FixedOfferDepths);
	return Rule;
}

void RefreshExitOfferRuleDisplayTitles(TArray<FMA_RoomExitOfferTypeRule>& Rules)
{
	const UEnum* RoomTypeEnum = StaticEnum<ERoomType>();
	for (FMA_RoomExitOfferTypeRule& Rule : Rules)
	{
		const FString RoomTypeName = RoomTypeEnum
			? RoomTypeEnum->GetNameStringByValue(static_cast<int64>(Rule.RoomType))
			: TEXT("Unknown");

		Rule.DisplayTitle = FString::Printf(
			TEXT("%s / W %.2f / Region %d-%s / Run %d-%s"),
			*RoomTypeName,
			Rule.Weight,
			Rule.MinOffersPerRegion,
			Rule.MaxOffersPerRegion > 0 ? *FString::FromInt(Rule.MaxOffersPerRegion) : TEXT("NoMax"),
			Rule.MinOffersPerRun,
			Rule.MaxOffersPerRun > 0 ? *FString::FromInt(Rule.MaxOffersPerRun) : TEXT("NoMax"));
	}
}

bool HasFixedDepths(const FMA_RoomExitOfferTypeRule& Rule, int32 FirstDepth, int32 SecondDepth)
{
	return Rule.FixedOfferDepths.Num() == 2
		&& Rule.FixedOfferDepths.Contains(FirstDepth)
		&& Rule.FixedOfferDepths.Contains(SecondDepth);
}

void MigrateForcedShopEventDefaults(TArray<FMA_RoomExitOfferTypeRule>& Rules)
{
	for (FMA_RoomExitOfferTypeRule& Rule : Rules)
	{
		if (Rule.RoomType == ERoomType::Shop
			&& FMath::IsNearlyEqual(Rule.Weight, 0.2f)
			&& Rule.MinOffersPerRegion == 1
			&& Rule.MaxOffersPerRegion == 3
			&& Rule.FixedOfferDepths.IsEmpty())
		{
			Rule.Weight = 0.12f;
			Rule.MinOffersPerRegion = 0;
			Rule.MaxOffersPerRegion = 2;
		}

		if (Rule.RoomType == ERoomType::Event
			&& FMath::IsNearlyZero(Rule.Weight)
			&& Rule.MinOffersPerRegion == 0
			&& Rule.MaxOffersPerRegion == 2
			&& HasFixedDepths(Rule, 2, 8))
		{
			Rule.Weight = 0.10f;
			Rule.FixedOfferDepths.Reset();
		}
	}
}

void AddTokenIfValid(TArray<FGameplayTag>& Tags, const TCHAR* TagName)
{
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(TagName), false);
	if (Tag.IsValid())
	{
		Tags.Add(Tag);
	}
}
}

UMA_RoomExitOfferGenerationData::UMA_RoomExitOfferGenerationData()
{
	RoomTypeRules.Add(MakeExitOfferRule(ERoomType::Combat, 1.0f, true, 0, 0));
	RoomTypeRules.Add(MakeExitOfferRule(ERoomType::Elite, 0.25f, true, 2, 6));
	RoomTypeRules.Add(MakeExitOfferRule(ERoomType::Shop, 0.12f, false, 0, 2));
	RoomTypeRules.Add(MakeExitOfferRule(ERoomType::Event, 0.10f, false, 0, 2));
	RoomTypeRules.Add(MakeExitOfferRule(ERoomType::Gem, 0.35f, false, 0, 0));

	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Flame"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Lightning"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Wind"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Ice"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Light"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Dark"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Earth"));
	AddTokenIfValid(RewardThemeTokens, TEXT("Set.Token.Blood"));

	RefreshExitOfferRuleDisplayTitles(RoomTypeRules);
}

ERoomType UMA_RoomExitOfferGenerationData::GetRegionStartRoomType(int32 RegionIndex) const
{
	return RegionIndex <= 0 ? FirstRegionStartRoomType : SubsequentRegionStartRoomType;
}

int32 UMA_RoomExitOfferGenerationData::GetResolvedBossDepthOffset() const
{
	return BossDepthOffset >= 0
		? BossDepthOffset
		: FMath::Max(0, RegionLength - 1);
}

int32 UMA_RoomExitOfferGenerationData::GetBossAbsoluteDepth(int32 RegionStartDepth) const
{
	return RegionStartDepth + GetResolvedBossDepthOffset();
}

#if WITH_EDITOR
void UMA_RoomExitOfferGenerationData::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshExitOfferRuleDisplayTitles(RoomTypeRules);
}

void UMA_RoomExitOfferGenerationData::PostLoad()
{
	Super::PostLoad();
	MigrateForcedShopEventDefaults(RoomTypeRules);
	RefreshExitOfferRuleDisplayTitles(RoomTypeRules);
}
#endif
