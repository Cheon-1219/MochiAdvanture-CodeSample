#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_AreaNameWidget.generated.h"

class UTextBlock;

UCLASS()
class MOCHIADVANTURE_API UMA_AreaNameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Area Name")
	void SetAreaNameText(const FText& InText);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AreaNameTextBlock;
};
