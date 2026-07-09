#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_RunRewardDetailsWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;

/**
 * Run Overview 전용 Reward 상세 위젯.
 * 수령 전 확인용 MA_RewardInfoWidget과 별도로, 확장 상세 설명까지 표시한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_RunRewardDetailsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetRewardInfo(const FMA_RewardItemInfo& Info);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FlavorText;

private:
	FMA_RewardItemInfo CachedInfo;
};
