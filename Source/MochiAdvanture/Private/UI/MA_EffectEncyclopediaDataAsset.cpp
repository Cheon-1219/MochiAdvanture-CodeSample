#include "UI/MA_EffectEncyclopediaDataAsset.h"

#if WITH_EDITOR
void UMA_EffectEncyclopediaDataAsset::SortByDisplayName()
{
	Entries.StableSort([](const FMAEffectEncyclopediaEntry& A, const FMAEffectEncyclopediaEntry& B)
	{
		const FString AName = A.DisplayName.ToString();
		const FString BName = B.DisplayName.ToString();
		return AName.Compare(BName, ESearchCase::IgnoreCase) < 0;
	});

	(void)MarkPackageDirty();
}
#endif
