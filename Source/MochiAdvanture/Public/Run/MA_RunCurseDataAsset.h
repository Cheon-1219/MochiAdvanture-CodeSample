#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RunCurseDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMA_RunCurseStackChanceRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	FString DisplayTitle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse", meta = (ToolTip = "배열 인덱스와 자동으로 동기화되는 저주 스택입니다."))
	int32 CurseStack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnhancementChance = 0.f;
};

USTRUCT(BlueprintType)
struct FMA_RunCurseEnhancement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	bool bEnhanced = false;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	int32 CurseStack = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	float EnhancementChance = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	float HealthMultiplier = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	float DamageMultiplier = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	float ScaleMultiplier = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse")
	float SpeedMultiplier = 1.f;
};

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RunCurseDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	int32 GetStackGainForRoomType(ERoomType RoomType) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	float GetEnhancementChanceForStack(int32 CurseStack) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Stack", meta = (ClampMin = "0"))
	int32 MaxCurseStack = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Stack", meta = (ClampMin = "0"))
	int32 CombatRoomStackGain = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Stack", meta = (ClampMin = "0"))
	int32 EliteRoomStackGain = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Chance", meta = (TitleProperty = "DisplayTitle"))
	TArray<FMA_RunCurseStackChanceRule> StackChanceRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Enhancement", meta = (ClampMin = "0.01"))
	float HealthMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Enhancement", meta = (ClampMin = "0.01"))
	float DamageMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Enhancement", meta = (ClampMin = "0.01"))
	float ScaleMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run|Curse|Enhancement", meta = (ClampMin = "0.01"))
	float SpeedMultiplier = 1.25f;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
