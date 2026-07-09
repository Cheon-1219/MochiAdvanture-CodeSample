#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_PlayerFloatingMessageWidget.generated.h"

class UTextBlock;

UCLASS()
class MOCHIADVANTURE_API UMA_PlayerFloatingMessageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetMessage(const FText& InMessage);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetMessageColor(const FLinearColor& InColor);

	void SetSpawnWorldPos(FVector InWorldPos);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(EditDefaultsOnly, Category = "Floating Message", meta = (ClampMin = "0.0"))
	float FadeInDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Floating Message", meta = (ClampMin = "0.0"))
	float HoldDuration = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Floating Message", meta = (ClampMin = "0.01"))
	float FadeDuration = 0.175f;

	UPROPERTY(EditDefaultsOnly, Category = "Floating Message")
	float RiseWorldDistance = 36.f;

private:
	FVector SpawnWorldPos = FVector::ZeroVector;
	float ElapsedTime = 0.f;
};
