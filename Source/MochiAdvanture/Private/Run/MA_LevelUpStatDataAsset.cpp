#include "Run/MA_LevelUpStatDataAsset.h"

namespace
{
	FGameplayTag MARequestOptionalTag(const TCHAR* TagName)
	{
		return FGameplayTag::RequestGameplayTag(FName(TagName), false);
	}

#if WITH_EDITOR
	void RefreshLevelUpStatDisplayTitles(TArray<FMA_LevelUpStatEntry>& Entries)
	{
		for (FMA_LevelUpStatEntry& Entry : Entries)
		{
			const FString NameString = Entry.DisplayName.IsEmpty()
				? Entry.StatTag.ToString()
				: Entry.DisplayName.ToString();
			const FString CostString = FString::Printf(TEXT("Cost %d"), FMath::Max(1, Entry.StatPointCost));
			Entry.DisplayTitle = NameString.IsEmpty()
				? CostString
				: FString::Printf(TEXT("%s (%s)"), *NameString, *CostString);
		}
	}

	void AddDefaultPayloadToken(FMA_LevelUpStatEntry& Entry, const TCHAR* TokenName, int32 Count = 1)
	{
		const FGameplayTag TokenTag = MARequestOptionalTag(TokenName);
		if (TokenTag.IsValid() && Count != 0)
		{
			Entry.PayloadTokensPerRank.Add(TokenTag, Count);
		}
	}

	FMA_LevelUpStatEntry MakeDefaultLevelUpStatEntry(
		const TCHAR* StatTagName,
		const FText& DisplayName,
		const FText& Description,
		int32 DisplayPriority,
		int32 StatPointCost)
	{
		FMA_LevelUpStatEntry Entry;
		Entry.StatTag = MARequestOptionalTag(StatTagName);
		Entry.DisplayName = DisplayName;
		Entry.Description = Description;
		Entry.DisplayPriority = DisplayPriority;
		Entry.StatPointCost = FMath::Max(1, StatPointCost);
		return Entry;
	}
#endif
}

bool UMA_LevelUpStatDataAsset::FindEntry(FGameplayTag StatTag, FMA_LevelUpStatEntry& OutEntry) const
{
	OutEntry = FMA_LevelUpStatEntry();
	if (!StatTag.IsValid())
	{
		return false;
	}

	for (const FMA_LevelUpStatEntry& Entry : Entries)
	{
		if (Entry.StatTag == StatTag)
		{
			OutEntry = Entry;
			return true;
		}
	}

	return false;
}

TArray<FMA_LevelUpStatEntry> UMA_LevelUpStatDataAsset::GetSortedEntries() const
{
	TArray<FMA_LevelUpStatEntry> SortedEntries = Entries;
	SortedEntries.Sort([](const FMA_LevelUpStatEntry& A, const FMA_LevelUpStatEntry& B)
	{
		if (A.DisplayPriority != B.DisplayPriority)
		{
			return A.DisplayPriority < B.DisplayPriority;
		}

		const FString AName = A.DisplayName.ToString();
		const FString BName = B.DisplayName.ToString();
		if (AName != BName)
		{
			return AName < BName;
		}

		return A.StatTag.ToString() < B.StatTag.ToString();
	});

	return SortedEntries;
}

#if WITH_EDITOR
void UMA_LevelUpStatDataAsset::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshLevelUpStatDisplayTitles(Entries);
}

void UMA_LevelUpStatDataAsset::PostLoad()
{
	Super::PostLoad();
	RefreshLevelUpStatDisplayTitles(Entries);
}

void UMA_LevelUpStatDataAsset::SortByDisplayPriority()
{
	Entries = GetSortedEntries();
	RefreshLevelUpStatDisplayTitles(Entries);
	MarkPackageDirty();
}

void UMA_LevelUpStatDataAsset::ResetToDefaultFiveStats()
{
	Entries.Reset();

	FMA_LevelUpStatEntry Power = MakeDefaultLevelUpStatEntry(
		TEXT("LevelUpStat.Power"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "PowerName", "힘"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "PowerDescription", "공격력과 투사체 크기를 증가시킵니다."),
		10,
		1);
	AddDefaultPayloadToken(Power, TEXT("State.Stat.Flat.Damage"));
	AddDefaultPayloadToken(Power, TEXT("State.Stat.Flat.ProjectileScale"));
	Entries.Add(Power);

	FMA_LevelUpStatEntry Agility = MakeDefaultLevelUpStatEntry(
		TEXT("LevelUpStat.Agility"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "AgilityName", "민첩"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "AgilityDescription", "공격 속도와 이동 속도를 증가시킵니다."),
		20,
		1);
	AddDefaultPayloadToken(Agility, TEXT("State.Stat.Flat.AttackSpeed"));
	AddDefaultPayloadToken(Agility, TEXT("State.Stat.Flat.MaxSpeed"));
	Entries.Add(Agility);

	FMA_LevelUpStatEntry Focus = MakeDefaultLevelUpStatEntry(
		TEXT("LevelUpStat.Focus"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "FocusName", "집중"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "FocusDescription", "투사체 속도와 사거리를 증가시킵니다."),
		30,
		1);
	AddDefaultPayloadToken(Focus, TEXT("State.Stat.Flat.ProjectileSpeed"));
	AddDefaultPayloadToken(Focus, TEXT("State.Stat.Flat.Range"));
	Entries.Add(Focus);

	FMA_LevelUpStatEntry Barrage = MakeDefaultLevelUpStatEntry(
		TEXT("LevelUpStat.Barrage"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "BarrageName", "탄막"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "BarrageDescription", "투사체 수와 투사체 속도를 증가시킵니다."),
		40,
		10);
	AddDefaultPayloadToken(Barrage, TEXT("State.Stat.Flat.ProjectileCount"));
	AddDefaultPayloadToken(Barrage, TEXT("State.Stat.Flat.ProjectileSpeed"));
	Entries.Add(Barrage);

	FMA_LevelUpStatEntry Pierce = MakeDefaultLevelUpStatEntry(
		TEXT("LevelUpStat.Pierce"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "PierceName", "관통"),
		NSLOCTEXT("MA_LevelUpStatDataAsset", "PierceDescription", "관통 수와 사거리를 증가시킵니다."),
		50,
		1);
	AddDefaultPayloadToken(Pierce, TEXT("State.Stat.Flat.Pierce"));
	AddDefaultPayloadToken(Pierce, TEXT("State.Stat.Flat.Range"));
	Entries.Add(Pierce);

	RefreshLevelUpStatDisplayTitles(Entries);
	MarkPackageDirty();
}
#endif
