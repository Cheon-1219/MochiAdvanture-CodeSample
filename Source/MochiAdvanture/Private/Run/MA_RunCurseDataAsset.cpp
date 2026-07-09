#include "Run/MA_RunCurseDataAsset.h"

#if WITH_EDITOR
static void RefreshRunCurseStackChanceDisplayTitles(TArray<FMA_RunCurseStackChanceRule>& Rules)
{
	for (int32 RuleIndex = 0; RuleIndex < Rules.Num(); ++RuleIndex)
	{
		FMA_RunCurseStackChanceRule& Rule = Rules[RuleIndex];
		Rule.CurseStack = RuleIndex;
		Rule.DisplayTitle = FString::Printf(TEXT("Curse Stack %d"), Rule.CurseStack);
	}
}
#endif

int32 UMA_RunCurseDataAsset::GetStackGainForRoomType(ERoomType RoomType) const
{
	switch (RoomType)
	{
	case ERoomType::Combat:
		return FMath::Max(0, CombatRoomStackGain);
	case ERoomType::Elite:
		return FMath::Max(0, EliteRoomStackGain);
	default:
		return 0;
	}
}

float UMA_RunCurseDataAsset::GetEnhancementChanceForStack(int32 CurseStack) const
{
	const int32 QueryStack = FMath::Max(0, CurseStack);
	const float MatchedChance = StackChanceRules.IsValidIndex(QueryStack)
		? StackChanceRules[QueryStack].EnhancementChance
		: 0.f;

	return FMath::Clamp(MatchedChance, 0.f, 1.f);
}

#if WITH_EDITOR
void UMA_RunCurseDataAsset::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshRunCurseStackChanceDisplayTitles(StackChanceRules);
}

void UMA_RunCurseDataAsset::PostLoad()
{
	Super::PostLoad();
	RefreshRunCurseStackChanceDisplayTitles(StackChanceRules);
}
#endif
