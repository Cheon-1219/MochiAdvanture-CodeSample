#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MA_ElementVisualData.generated.h"

class UDamageType;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_ElementVisualDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Element", meta = (Categories = "Set.Token"))
	FGameplayTag SetTokenTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Element")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Element")
	FLinearColor Color = FLinearColor::White;
};

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_ElementVisualData : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Element", meta = (TitleProperty = "SetTokenTag"))
	TArray<FMA_ElementVisualDefinition> Elements;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Element")
	FLinearColor DefaultColor = FLinearColor::White;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Element")
	FLinearColor GetColorForSetToken(FGameplayTag SetTokenTag) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Element")
	FLinearColor GetColorForDamageType(TSubclassOf<UDamageType> DamageTypeClass) const;

	bool TryGetColorForSetToken(const FGameplayTag& SetTokenTag, FLinearColor& OutColor) const;
	bool TryGetColorForDamageType(TSubclassOf<UDamageType> DamageTypeClass, FLinearColor& OutColor) const;
};
