#include "Contents/MA_RewardItemPoolData.h"

#if WITH_EDITOR
void UMA_RewardItemPoolData::SearchItem()
{
	SearchResults.Empty();

	const FString Keyword = SearchKeyword.TrimStartAndEnd();
	if (Keyword.IsEmpty())
	{
		SearchResults.Add(TEXT("검색어를 입력하세요."));
		return;
	}

	for (const auto& Pair : ItemRarityMap)
	{
		const FString ClassName = Pair.Key.GetAssetName();
		if (ClassName.Contains(Keyword, ESearchCase::IgnoreCase))
		{
			const FString RarityStr = UEnum::GetDisplayValueAsText(Pair.Value).ToString();
			SearchResults.Add(FString::Printf(TEXT("[%s]  %s"), *RarityStr, *ClassName));
		}
	}

	if (SearchResults.IsEmpty())
	{
		SearchResults.Add(FString::Printf(TEXT("'%s'에 해당하는 아이템이 없습니다."), *Keyword));
	}
}

void UMA_RewardItemPoolData::SortByRarity()
{
	// TMap은 순서 보장이 없으므로 배열로 꺼내 정렬 후 재삽입
	TArray<TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>> Pairs;
	for (const auto& Pair : ItemRarityMap)
	{
		Pairs.Add(Pair);
	}

	Pairs.StableSort([](const TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>& A,
	                    const TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>& B)
	{
		return (uint8)A.Value < (uint8)B.Value;
	});

	ItemRarityMap.Empty();
	for (const auto& Pair : Pairs)
	{
		ItemRarityMap.Add(Pair.Key, Pair.Value);
	}

	(void)MarkPackageDirty();
}

void UMA_RewardItemPoolData::SortByKeyName()
{
	TArray<TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>> Pairs;
	for (const auto& Pair : ItemRarityMap)
	{
		Pairs.Add(Pair);
	}

	Pairs.StableSort([](const TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>& A,
	                    const TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>& B)
	{
		const FString AName = A.Key.GetAssetName();
		const FString BName = B.Key.GetAssetName();
		return AName.Compare(BName, ESearchCase::IgnoreCase) < 0;
	});

	ItemRarityMap.Empty();
	for (const auto& Pair : Pairs)
	{
		ItemRarityMap.Add(Pair.Key, Pair.Value);
	}

	(void)MarkPackageDirty();
}
#endif
