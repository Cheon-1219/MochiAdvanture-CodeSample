#include "Room/MA_RoomTypeWeightData.h"

#if WITH_EDITOR
static void RefreshRoomTypeWeightDisplayTitles(TArray<FDepthRoomTypeWeightRule>& Rules)
{
	for (int32 i = 0; i < Rules.Num(); ++i)
	{
		FDepthRoomTypeWeightRule& Rule = Rules[i];
		Rule.Depth = i;
		Rule.DisplayTitle = FString::Printf(TEXT("Depth %d"), Rule.Depth);

		for (FRoomTypeWeightEntry& Entry : Rule.TypeWeights)
		{
			Entry.DisplayTitle = FString::Printf(
				TEXT("%s / %.2f"),
				*UEnum::GetValueAsString(Entry.RoomType).Replace(TEXT("ERoomType::"), TEXT("")),
				Entry.Weight);
		}
	}
}

void UMA_RoomTypeWeightData::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshRoomTypeWeightDisplayTitles(Rules);
}

void UMA_RoomTypeWeightData::PostLoad()
{
	Super::PostLoad();
	RefreshRoomTypeWeightDisplayTitles(Rules);
}

#endif
