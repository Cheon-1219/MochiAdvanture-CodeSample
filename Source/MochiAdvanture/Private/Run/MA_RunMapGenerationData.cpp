#include "Run/MA_RunMapGenerationData.h"

namespace
{
FMA_RunMapRoomTypeDistributionRule MakeDistributionRule(
	ERoomType RoomType,
	int32 SoftMinCount,
	int32 SoftMaxCount,
	float UnderMinBoost,
	float OverMaxMultiplier,
	float SameFloorMultiplier,
	int32 NearbyFloorRadius,
	float NearbyFloorMultiplier,
	float IncomingRepeatMultiplier,
	int32 StarvationFloorGap,
	float StarvationBoost,
	bool bExcludePreBossFloorFromQuota)
{
	FMA_RunMapRoomTypeDistributionRule Rule;
	Rule.RoomType = RoomType;
	Rule.SoftMinCount = SoftMinCount;
	Rule.SoftMaxCount = SoftMaxCount;
	Rule.UnderMinBoost = UnderMinBoost;
	Rule.OverMaxMultiplier = OverMaxMultiplier;
	Rule.SameFloorMultiplier = SameFloorMultiplier;
	Rule.NearbyFloorRadius = NearbyFloorRadius;
	Rule.NearbyFloorMultiplier = NearbyFloorMultiplier;
	Rule.IncomingRepeatMultiplier = IncomingRepeatMultiplier;
	Rule.StarvationFloorGap = StarvationFloorGap;
	Rule.StarvationBoost = StarvationBoost;
	Rule.bExcludePreBossFloorFromQuota = bExcludePreBossFloorFromQuota;
	return Rule;
}

void EnsureDefaultDistributionRules(TArray<FMA_RunMapRoomTypeDistributionRule>& Rules)
{
	if (!Rules.IsEmpty())
	{
		return;
	}

	Rules.Add(MakeDistributionRule(ERoomType::Shop, 2, 4, 4.0f, 0.05f, 0.05f, 2, 0.35f, 0.35f, 4, 1.8f, false));
	Rules.Add(MakeDistributionRule(ERoomType::Rest, 2, 4, 4.0f, 0.05f, 0.05f, 2, 0.35f, 0.35f, 4, 1.8f, true));
	Rules.Add(MakeDistributionRule(ERoomType::Elite, 4, 6, 3.0f, 0.15f, 0.20f, 1, 0.55f, 0.35f, 3, 1.5f, false));
	Rules.Add(MakeDistributionRule(ERoomType::Combat, 0, 0, 1.0f, 1.0f, 0.55f, 0, 1.0f, 1.0f, 0, 1.0f, false));
	Rules.Add(MakeDistributionRule(ERoomType::Event, 0, 0, 1.0f, 1.0f, 0.35f, 0, 1.0f, 1.0f, 0, 1.0f, false));
}

void RefreshDistributionDisplayTitles(TArray<FMA_RunMapRoomTypeDistributionRule>& Rules)
{
	for (FMA_RunMapRoomTypeDistributionRule& Rule : Rules)
	{
		Rule.DisplayTitle = FString::Printf(
			TEXT("%s / Min %d / Max %d"),
			*UEnum::GetValueAsString(Rule.RoomType).Replace(TEXT("ERoomType::"), TEXT("")),
			Rule.SoftMinCount,
			Rule.SoftMaxCount);
	}
}
}

UMA_RunMapGenerationData::UMA_RunMapGenerationData()
{
	EnsureDefaultDistributionRules(RoomTypeDistributionRules);
	RefreshDistributionDisplayTitles(RoomTypeDistributionRules);
}

const FMA_RunMapFloorRule* UMA_RunMapGenerationData::FindRuleForFloor(int32 FloorIndex) const
{
	for (const FMA_RunMapFloorRule& Rule : FloorRules)
	{
		if (Rule.FloorIndex == FloorIndex)
		{
			return &Rule;
		}
	}
	return nullptr;
}

#if WITH_EDITOR
static void RefreshRunMapGenerationDisplayTitles(TArray<FMA_RunMapFloorRule>& Rules)
{
	for (int32 RuleIndex = 0; RuleIndex < Rules.Num(); ++RuleIndex)
	{
		FMA_RunMapFloorRule& Rule = Rules[RuleIndex];
		Rule.FloorIndex = RuleIndex;
		Rule.DisplayTitle = FString::Printf(TEXT("Floor %d"), Rule.FloorIndex);
		for (FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
		{
			Entry.DisplayTitle = FString::Printf(
				TEXT("%s / %.2f"),
				*UEnum::GetValueAsString(Entry.RoomType).Replace(TEXT("ERoomType::"), TEXT("")),
				Entry.Weight);
		}
	}
}

void UMA_RunMapGenerationData::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	EnsureDefaultDistributionRules(RoomTypeDistributionRules);
	RefreshRunMapGenerationDisplayTitles(FloorRules);
	RefreshDistributionDisplayTitles(RoomTypeDistributionRules);
}

void UMA_RunMapGenerationData::PostLoad()
{
	Super::PostLoad();
	EnsureDefaultDistributionRules(RoomTypeDistributionRules);
	RefreshRunMapGenerationDisplayTitles(FloorRules);
	RefreshDistributionDisplayTitles(RoomTypeDistributionRules);
}
#endif
