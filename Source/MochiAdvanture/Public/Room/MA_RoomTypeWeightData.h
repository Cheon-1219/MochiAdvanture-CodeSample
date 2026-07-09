#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RoomTypeWeightData.generated.h"

/** Weight entry used to choose the next room type at a given depth. */
USTRUCT(BlueprintType)
struct FRoomTypeWeightEntry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ERoomType RoomType = ERoomType::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float Weight = 1.0f;
};

/** Exact-depth rule for selecting the next room type. */
USTRUCT(BlueprintType)
struct FDepthRoomTypeWeightRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString DisplayTitle;

	UPROPERTY(BlueprintReadOnly)
	int32 Depth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (TitleProperty = "DisplayTitle"))
	TArray<FRoomTypeWeightEntry> TypeWeights;
};

/** Data asset that defines room-type selection weights per run depth. */
UCLASS()
class MOCHIADVANTURE_API UMA_RoomTypeWeightData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (TitleProperty = "DisplayTitle"))
	TArray<FDepthRoomTypeWeightRule> Rules;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
