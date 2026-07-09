#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_ResolvedReward.h"
#include "MA_RewardChoiceTypes.generated.h"

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RewardChoiceEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FMA_ResolvedReward Reward;
};
