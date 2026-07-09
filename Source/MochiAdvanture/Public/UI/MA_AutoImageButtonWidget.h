#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "MA_AutoImageButtonWidget.generated.h"

class UButton;
class UBorder;
class UTextBlock;
class UWidget;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAutoImageButtonEvent);

UCLASS()
class MOCHIADVANTURE_API UMA_AutoImageButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	explicit UMA_AutoImageButtonWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetNormalBrush(const FSlateBrush& InBrush);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetButtonText(const FText& InText);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetButtonTextColor(FLinearColor InColor);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetHoverSound(USoundBase* InSound);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetClickSound(USoundBase* InSound);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetPressedSound(USoundBase* InSound);

	UFUNCTION(BlueprintCallable, Category = "Auto Image Button")
	void SetButtonEnabled(bool bInEnabled);

	UFUNCTION(BlueprintPure, Category = "Auto Image Button")
	bool IsButtonEnabled() const { return bButtonEnabled; }

	UPROPERTY(BlueprintAssignable, Category = "Auto Image Button|Event")
	FOnAutoImageButtonEvent OnAutoButtonClicked;

	UPROPERTY(BlueprintAssignable, Category = "Auto Image Button|Event")
	FOnAutoImageButtonEvent OnAutoButtonHovered;

	UPROPERTY(BlueprintAssignable, Category = "Auto Image Button|Event")
	FOnAutoImageButtonEvent OnAutoButtonUnhovered;

	UPROPERTY(BlueprintAssignable, Category = "Auto Image Button|Event")
	FOnAutoImageButtonEvent OnAutoButtonPressed;

	UPROPERTY(BlueprintAssignable, Category = "Auto Image Button|Event")
	FOnAutoImageButtonEvent OnAutoButtonReleased;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> InputButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ButtonImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ButtonText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> VisualRoot;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Image")
	FSlateBrush NormalBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text")
	FText ButtonTextValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	FSlateFontInfo ButtonTextFont;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	FLinearColor ButtonTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	FVector2D ButtonTextShadowOffset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	FLinearColor ButtonTextShadowColorAndOpacity = FLinearColor::Transparent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	FSlateBrush ButtonTextStrikeBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style", meta = (ClampMin = "0.0"))
	float ButtonTextMinDesiredWidth = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	ETextTransformPolicy ButtonTextTransformPolicy = ETextTransformPolicy::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	ETextOverflowPolicy ButtonTextOverflowPolicy = ETextOverflowPolicy::Clip;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Text|Style")
	bool bTintButtonTextWithButtonState = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Image Button|SFX")
	TObjectPtr<USoundBase> HoverSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Image Button|SFX")
	TObjectPtr<USoundBase> ClickSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Image Button|SFX")
	TObjectPtr<USoundBase> PressedSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Image Button|SFX", meta = (ClampMin = "0.0"))
	float SFXVolumeMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Image Button|SFX", meta = (ClampMin = "0.1"))
	float SFXPitchMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Input")
	bool bUseTransparentButtonStyle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Auto Image Button|Input")
	bool bButtonEnabled = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual", meta = (ClampMin = "0.1"))
	float HoverScale = 1.06f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual", meta = (ClampMin = "0.1"))
	float PressedScale = 0.94f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual", meta = (ClampMin = "0.1"))
	float ClickPulseScale = 1.10f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual", meta = (ClampMin = "0.01"))
	float ClickPulseDuration = 0.18f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual", meta = (ClampMin = "0.0"))
	float VisualInterpSpeed = 18.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual")
	FLinearColor NormalTint = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual")
	FLinearColor HoverTint = FLinearColor(1.14f, 1.14f, 1.14f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual")
	FLinearColor PressedTint = FLinearColor(0.82f, 0.82f, 0.82f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Auto Image Button|Visual")
	FLinearColor DisabledTint = FLinearColor(0.45f, 0.45f, 0.45f, 0.72f);

private:
	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonUnhovered();

	UFUNCTION()
	void HandleButtonPressed();

	UFUNCTION()
	void HandleButtonReleased();

	void BindInputButton();
	void UnbindInputButton();
	void PlayButtonSound(USoundBase* Sound) const;
	void ApplyTransparentButtonStyle() const;
	void ApplyNormalBrush() const;
	void ApplyButtonText() const;
	void ApplyButtonTextStyle() const;
	void CacheBaseVisualTransformIfNeeded();
	void ApplyInteractionVisuals(float InDeltaTime);
	void ApplyInteractionVisualsImmediate();
	float ResolveTargetScale() const;
	float ResolveClickPulseScale() const;
	FLinearColor ResolveTargetTint() const;
	FLinearColor ResolveTargetTextColor() const;
	UWidget* GetTargetVisualWidget() const;

	FVector2D BaseVisualScale = FVector2D(1.f, 1.f);
	FVector2D BaseVisualTranslation = FVector2D::ZeroVector;
	float CurrentScaleMultiplier = 1.f;
	FLinearColor CurrentTint = FLinearColor::White;
	bool bHasCachedBaseVisualTransform = false;
	bool bIsHovered = false;
	bool bIsPressed = false;
	bool bClickPulsePlaying = false;
	float ClickPulseElapsedTime = 0.f;
};
