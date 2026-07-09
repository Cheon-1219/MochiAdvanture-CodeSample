#pragma once

#include "CoreMinimal.h"
#include "UI/MA_BaseNPCWidget.h"
#include "MA_PenitentWidget.generated.h"

class UButton;
class UTextBlock;
class AMA_PenitentNPC;

UCLASS()
class MOCHIADVANTURE_API UMA_PenitentWidget : public UMA_BaseNPCWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void OnInitialized() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmButton;

	/** 소모될 HP 수량 표시 (선택). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HPCostText;

	/** 획득할 Soul 수량 표시 (선택). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulGainText;

private:
	UFUNCTION()
	void OnConfirmClicked();

	void RefreshPreview();

	UPROPERTY()
	TObjectPtr<AMA_PenitentNPC> PenitentNPC;
};
