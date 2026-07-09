#include "Run/MA_ExperienceLevelDataAsset.h"

#if WITH_EDITOR
static void RefreshExperienceLevelDisplayTitles(TArray<FMA_ExperienceLevelRequirement>& LevelRequirements)
{
	for (int32 Index = 0; Index < LevelRequirements.Num(); ++Index)
	{
		FMA_ExperienceLevelRequirement& Requirement = LevelRequirements[Index];
		Requirement.Level = Index + 1;
		Requirement.DisplayTitle = FString::Printf(
			TEXT("Level %d -> %d"),
			Requirement.Level,
			Requirement.Level + 1);
	}
}
#endif

bool UMA_ExperienceLevelDataAsset::GetRequiredExperienceForLevel(int32 Level, int32& OutRequiredExperience) const
{
	OutRequiredExperience = 0;

	const int32 RequirementIndex = Level - 1;
	if (!LevelRequirements.IsValidIndex(RequirementIndex))
	{
		return false;
	}

	OutRequiredExperience = FMath::Max(0, LevelRequirements[RequirementIndex].RequiredExperience);
	return OutRequiredExperience > 0;
}

int32 UMA_ExperienceLevelDataAsset::GetMaxLevel() const
{
	return FMath::Max(1, LevelRequirements.Num() + 1);
}

bool UMA_ExperienceLevelDataAsset::IsMaxLevel(int32 Level) const
{
	return Level >= GetMaxLevel();
}

#if WITH_EDITOR
void UMA_ExperienceLevelDataAsset::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshExperienceLevelDisplayTitles(LevelRequirements);
}

void UMA_ExperienceLevelDataAsset::PostLoad()
{
	Super::PostLoad();
	RefreshExperienceLevelDisplayTitles(LevelRequirements);
}
#endif
