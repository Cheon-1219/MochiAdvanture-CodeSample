#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_SimpleTextWidget.generated.h"

class UTextBlock;

UCLASS()
class MOCHIADVANTURE_API UMA_SimpleTextWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetText(const FText& InText);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;
};
