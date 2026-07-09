#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "MA_DodgeSkillDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMADodgeSkillEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	int32 Priority = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	FGameplayTagContainer RequiredTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	TSubclassOf<UMA_DodgeSkill> SkillClass;
};

UCLASS()
class MOCHIADVANTURE_API UMA_DodgeSkillDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge", meta = (TitleProperty = "RequiredTags"))
	TArray<FMADodgeSkillEntry> Entries;
};
