#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MA_LevelUpStatDataAsset.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_LevelUpStatEntry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Level Up Stat")
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (Categories = "LevelUpStat"))
	FGameplayTag StatTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat")
	int32 DisplayPriority = 0;

	/** 0이면 무제한 강화 가능. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (ClampMin = "0"))
	int32 MaxRank = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (ClampMin = "1"))
	int32 StatPointCost = 1;

	/** 강화 1회마다 RewardTokenPayloadData에서 찾아 적용할 payload token 목록. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (Categories = "State.Stat,State.Skill,State.Effect,State.CC,State.Immune,State.Reward,Attack,Set.Tier"))
	TMap<FGameplayTag, int32> PayloadTokensPerRank;
};

/**
 * 경험치 레벨업으로 얻은 Stat Point를 어떤 묶음 스탯에 투자할지 정의한다.
 * 실제 효과는 RewardTokenPayloadData의 payload token을 재사용한다.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_LevelUpStatDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Level Up Stat")
	bool FindEntry(FGameplayTag StatTag, FMA_LevelUpStatEntry& OutEntry) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Level Up Stat")
	TArray<FMA_LevelUpStatEntry> GetSortedEntries() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (ClampMin = "0"))
	int32 StatPointsPerLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Up Stat", meta = (TitleProperty = "DisplayTitle"))
	TArray<FMA_LevelUpStatEntry> Entries;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;

	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByDisplayPriority();

	UFUNCTION(CallInEditor, Category = "Editor")
	void ResetToDefaultFiveStats();
#endif
};
