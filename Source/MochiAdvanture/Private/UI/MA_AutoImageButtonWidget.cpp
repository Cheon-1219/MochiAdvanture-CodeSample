#include "UI/MA_AutoImageButtonWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

UMA_AutoImageButtonWidget::UMA_AutoImageButtonWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ButtonTextFont = FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), 24);
}

void UMA_AutoImageButtonWidget::SetNormalBrush(const FSlateBrush& InBrush)
{
	NormalBrush = InBrush;
	ApplyNormalBrush();
}

void UMA_AutoImageButtonWidget::SetButtonText(const FText& InText)
{
	ButtonTextValue = InText;
	ApplyButtonText();
}

void UMA_AutoImageButtonWidget::SetButtonTextColor(FLinearColor InColor)
{
	ButtonTextColor = InColor;
	ApplyInteractionVisualsImmediate();
}

void UMA_AutoImageButtonWidget::SetHoverSound(USoundBase* InSound)
{
	HoverSound = InSound;
}

void UMA_AutoImageButtonWidget::SetClickSound(USoundBase* InSound)
{
	ClickSound = InSound;
}

void UMA_AutoImageButtonWidget::SetPressedSound(USoundBase* InSound)
{
	PressedSound = InSound;
}

void UMA_AutoImageButtonWidget::SetButtonEnabled(bool bInEnabled)
{
	bButtonEnabled = bInEnabled;
	bIsHovered = false;
	bIsPressed = false;

	if (InputButton)
	{
		InputButton->SetIsEnabled(bButtonEnabled);
	}

	ApplyInteractionVisualsImmediate();
}

void UMA_AutoImageButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	CacheBaseVisualTransformIfNeeded();
	ApplyNormalBrush();
	ApplyButtonText();
	ApplyButtonTextStyle();
	ApplyInteractionVisualsImmediate();
}

void UMA_AutoImageButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CacheBaseVisualTransformIfNeeded();
	ApplyNormalBrush();
	ApplyButtonText();
	ApplyButtonTextStyle();
	BindInputButton();

	if (InputButton)
	{
		if (bUseTransparentButtonStyle)
		{
			ApplyTransparentButtonStyle();
		}

		InputButton->SetIsEnabled(bButtonEnabled);
	}

	ApplyInteractionVisualsImmediate();
}

void UMA_AutoImageButtonWidget::NativeDestruct()
{
	UnbindInputButton();

	Super::NativeDestruct();
}

void UMA_AutoImageButtonWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ApplyInteractionVisuals(InDeltaTime);
}

void UMA_AutoImageButtonWidget::HandleButtonClicked()
{
	if (!bButtonEnabled)
	{
		return;
	}

	bClickPulsePlaying = true;
	ClickPulseElapsedTime = 0.f;
	PlayButtonSound(ClickSound);
	OnAutoButtonClicked.Broadcast();
}

void UMA_AutoImageButtonWidget::HandleButtonHovered()
{
	if (!bButtonEnabled)
	{
		return;
	}

	bIsHovered = true;
	PlayButtonSound(HoverSound);
	OnAutoButtonHovered.Broadcast();
}

void UMA_AutoImageButtonWidget::HandleButtonUnhovered()
{
	bIsHovered = false;
	bIsPressed = false;
	OnAutoButtonUnhovered.Broadcast();
}

void UMA_AutoImageButtonWidget::HandleButtonPressed()
{
	if (!bButtonEnabled)
	{
		return;
	}

	bIsPressed = true;
	PlayButtonSound(PressedSound);
	OnAutoButtonPressed.Broadcast();
}

void UMA_AutoImageButtonWidget::HandleButtonReleased()
{
	if (!bButtonEnabled)
	{
		return;
	}

	bIsPressed = false;
	OnAutoButtonReleased.Broadcast();
}

void UMA_AutoImageButtonWidget::BindInputButton()
{
	if (!InputButton)
	{
		return;
	}

	InputButton->OnClicked.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonClicked);
	InputButton->OnClicked.AddDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonClicked);
	InputButton->OnHovered.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonHovered);
	InputButton->OnHovered.AddDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonHovered);
	InputButton->OnUnhovered.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonUnhovered);
	InputButton->OnUnhovered.AddDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonUnhovered);
	InputButton->OnPressed.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonPressed);
	InputButton->OnPressed.AddDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonPressed);
	InputButton->OnReleased.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonReleased);
	InputButton->OnReleased.AddDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonReleased);
}

void UMA_AutoImageButtonWidget::UnbindInputButton()
{
	if (!InputButton)
	{
		return;
	}

	InputButton->OnClicked.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonClicked);
	InputButton->OnHovered.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonHovered);
	InputButton->OnUnhovered.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonUnhovered);
	InputButton->OnPressed.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonPressed);
	InputButton->OnReleased.RemoveDynamic(this, &UMA_AutoImageButtonWidget::HandleButtonReleased);
}

void UMA_AutoImageButtonWidget::PlayButtonSound(USoundBase* Sound) const
{
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySound2D(this, Sound, SFXVolumeMultiplier, SFXPitchMultiplier);
}

void UMA_AutoImageButtonWidget::ApplyTransparentButtonStyle() const
{
	if (!InputButton)
	{
		return;
	}

	FSlateBrush EmptyBrush;
	EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;

	FButtonStyle TransparentStyle;
	TransparentStyle.SetNormal(EmptyBrush);
	TransparentStyle.SetHovered(EmptyBrush);
	TransparentStyle.SetPressed(EmptyBrush);
	TransparentStyle.SetDisabled(EmptyBrush);
	InputButton->SetStyle(TransparentStyle);
}

void UMA_AutoImageButtonWidget::ApplyNormalBrush() const
{
	if (ButtonImage)
	{
		ButtonImage->SetBrush(NormalBrush);
	}
}

void UMA_AutoImageButtonWidget::ApplyButtonText() const
{
	if (ButtonText)
	{
		ButtonText->SetText(ButtonTextValue);
	}
}

void UMA_AutoImageButtonWidget::ApplyButtonTextStyle() const
{
	if (!ButtonText)
	{
		return;
	}

	ButtonText->SetFont(ButtonTextFont);
	ButtonText->SetShadowOffset(ButtonTextShadowOffset);
	ButtonText->SetShadowColorAndOpacity(ButtonTextShadowColorAndOpacity);
	ButtonText->SetStrikeBrush(ButtonTextStrikeBrush);
	ButtonText->SetMinDesiredWidth(ButtonTextMinDesiredWidth);
	ButtonText->SetTextTransformPolicy(ButtonTextTransformPolicy);
	ButtonText->SetTextOverflowPolicy(ButtonTextOverflowPolicy);
}

void UMA_AutoImageButtonWidget::CacheBaseVisualTransformIfNeeded()
{
	if (bHasCachedBaseVisualTransform)
	{
		return;
	}

	if (UWidget* TargetVisualWidget = GetTargetVisualWidget())
	{
		TargetVisualWidget->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		BaseVisualScale = TargetVisualWidget->GetRenderTransform().Scale;
		BaseVisualTranslation = TargetVisualWidget->GetRenderTransform().Translation;
	}

	bHasCachedBaseVisualTransform = true;
}

void UMA_AutoImageButtonWidget::ApplyInteractionVisuals(float InDeltaTime)
{
	CacheBaseVisualTransformIfNeeded();

	if (bClickPulsePlaying)
	{
		ClickPulseElapsedTime += InDeltaTime;
		if (ClickPulseElapsedTime >= ClickPulseDuration)
		{
			ClickPulseElapsedTime = ClickPulseDuration;
			bClickPulsePlaying = false;
		}
	}

	const float TargetScale = ResolveTargetScale();
	const FLinearColor TargetTint = ResolveTargetTint();

	CurrentScaleMultiplier = FMath::FInterpTo(CurrentScaleMultiplier, TargetScale, InDeltaTime, VisualInterpSpeed);
	CurrentTint.R = FMath::FInterpTo(CurrentTint.R, TargetTint.R, InDeltaTime, VisualInterpSpeed);
	CurrentTint.G = FMath::FInterpTo(CurrentTint.G, TargetTint.G, InDeltaTime, VisualInterpSpeed);
	CurrentTint.B = FMath::FInterpTo(CurrentTint.B, TargetTint.B, InDeltaTime, VisualInterpSpeed);
	CurrentTint.A = FMath::FInterpTo(CurrentTint.A, TargetTint.A, InDeltaTime, VisualInterpSpeed);

	if (UWidget* TargetVisualWidget = GetTargetVisualWidget())
	{
		TargetVisualWidget->SetRenderScale(BaseVisualScale * CurrentScaleMultiplier * ResolveClickPulseScale());
		TargetVisualWidget->SetRenderTranslation(BaseVisualTranslation);
	}

	if (ButtonImage)
	{
		ButtonImage->SetBrushColor(CurrentTint);
	}

	if (ButtonText)
	{
		ButtonText->SetColorAndOpacity(FSlateColor(ResolveTargetTextColor()));
	}
}

void UMA_AutoImageButtonWidget::ApplyInteractionVisualsImmediate()
{
	CacheBaseVisualTransformIfNeeded();

	CurrentScaleMultiplier = ResolveTargetScale();
	CurrentTint = ResolveTargetTint();

	if (UWidget* TargetVisualWidget = GetTargetVisualWidget())
	{
		TargetVisualWidget->SetRenderScale(BaseVisualScale * CurrentScaleMultiplier * ResolveClickPulseScale());
		TargetVisualWidget->SetRenderTranslation(BaseVisualTranslation);
	}

	if (ButtonImage)
	{
		ButtonImage->SetBrushColor(CurrentTint);
	}

	if (ButtonText)
	{
		ButtonText->SetColorAndOpacity(FSlateColor(ResolveTargetTextColor()));
	}
}

float UMA_AutoImageButtonWidget::ResolveTargetScale() const
{
	if (!bButtonEnabled)
	{
		return 1.f;
	}

	if (bIsPressed)
	{
		return PressedScale;
	}

	return bIsHovered ? HoverScale : 1.f;
}

float UMA_AutoImageButtonWidget::ResolveClickPulseScale() const
{
	if (!bClickPulsePlaying && ClickPulseElapsedTime >= ClickPulseDuration)
	{
		return 1.f;
	}

	const float Progress = ClickPulseDuration > 0.f ? FMath::Clamp(ClickPulseElapsedTime / ClickPulseDuration, 0.f, 1.f) : 1.f;
	if (Progress < 0.45f)
	{
		const float RiseProgress = FMath::Clamp(Progress / 0.45f, 0.f, 1.f);
		return FMath::InterpEaseOut(1.f, ClickPulseScale, RiseProgress, 2.f);
	}

	const float SettleProgress = FMath::Clamp((Progress - 0.45f) / 0.55f, 0.f, 1.f);
	return FMath::InterpEaseInOut(ClickPulseScale, 1.f, SettleProgress, 2.f);
}

FLinearColor UMA_AutoImageButtonWidget::ResolveTargetTint() const
{
	if (!bButtonEnabled)
	{
		return DisabledTint;
	}

	if (bIsPressed)
	{
		return PressedTint;
	}

	return bIsHovered ? HoverTint : NormalTint;
}

FLinearColor UMA_AutoImageButtonWidget::ResolveTargetTextColor() const
{
	if (!bTintButtonTextWithButtonState)
	{
		return ButtonTextColor;
	}

	return FLinearColor(
		FMath::Clamp(ButtonTextColor.R * CurrentTint.R, 0.f, 1.f),
		FMath::Clamp(ButtonTextColor.G * CurrentTint.G, 0.f, 1.f),
		FMath::Clamp(ButtonTextColor.B * CurrentTint.B, 0.f, 1.f),
		FMath::Clamp(ButtonTextColor.A * CurrentTint.A, 0.f, 1.f));
}

UWidget* UMA_AutoImageButtonWidget::GetTargetVisualWidget() const
{
	if (VisualRoot)
	{
		return VisualRoot;
	}

	return ButtonImage;
}
