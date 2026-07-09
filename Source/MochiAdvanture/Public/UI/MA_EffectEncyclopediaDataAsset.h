#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MA_EffectEncyclopediaDataAsset.generated.h"

/**
 * UI encyclopedia entry for explaining a status/effect concept.
 * The UI can create one row per entry in array order.
 */
USTRUCT(BlueprintType)
struct FMAEffectEncyclopediaEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (MultiLine = "true"))
	FText Description;
};

/**
 * Static text data for the effect encyclopedia UI.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_EffectEncyclopediaDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	/** Entries를 DisplayName 오름차순으로 정렬. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByDisplayName();
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TArray<FMAEffectEncyclopediaEntry> Entries;
};
