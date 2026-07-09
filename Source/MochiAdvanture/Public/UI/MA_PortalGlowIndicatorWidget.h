#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_PortalGlowIndicatorWidget.generated.h"

class UImage;

UCLASS()
class MOCHIADVANTURE_API UMA_PortalGlowIndicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Portal Glow")
	void SetGlowColorAndOpacity(FLinearColor InColor, float InOpacity);

protected:
	/** Legacy single-image fallback. Used when layered images are not present in the widget BP. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> GlowImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> GlowOuterImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> GlowCoreImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> GlowStreakImage;
};
