#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MA_ExperienceLevelDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMA_ExperienceLevelRequirement
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Experience")
	FString DisplayTitle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ToolTip = "이 요구량이 적용되는 현재 레벨입니다. 배열 인덱스 + 1로 자동 동기화됩니다."))
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "1", ToolTip = "이 레벨에서 다음 레벨로 오르기 위해 필요한 경험치입니다."))
	int32 RequiredExperience = 100;
};

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_ExperienceLevelDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Experience")
	bool GetRequiredExperienceForLevel(int32 Level, int32& OutRequiredExperience) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Experience")
	int32 GetMaxLevel() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Experience")
	bool IsMaxLevel(int32 Level) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (TitleProperty = "DisplayTitle"))
	TArray<FMA_ExperienceLevelRequirement> LevelRequirements;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
