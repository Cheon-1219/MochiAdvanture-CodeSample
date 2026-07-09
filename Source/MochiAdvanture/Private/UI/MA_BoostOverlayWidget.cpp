#include "UI/MA_BoostOverlayWidget.h"

#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	float ClampBoostIntensity(float Intensity)
	{
		return FMath::Clamp(Intensity, 0.1f, 2.f);
	}
}

void UMA_BoostOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(0.f);
	InitializeDynamicMaterial();
	ApplyMaterialParameters();
}

void UMA_BoostOverlayWidget::NativeDestruct()
{
	BorderMID = nullptr;
	Super::NativeDestruct();
}

void UMA_BoostOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float InterpSpeed = bStopping ? StopInterpSpeed : CoverageInterpSpeed;
	CurrentCoverage = FMath::FInterpTo(CurrentCoverage, TargetCoverage, InDeltaTime, InterpSpeed);
	CurrentAlpha = FMath::FInterpTo(CurrentAlpha, TargetAlpha, InDeltaTime, InterpSpeed);
	CurrentIntensity = FMath::FInterpTo(CurrentIntensity, TargetIntensity, InDeltaTime, InterpSpeed);
	CurrentColor = FMath::CInterpTo(CurrentColor, TargetColor, InDeltaTime, ColorInterpSpeed);

	if (PulseDuration > 0.f)
	{
		PulseElapsed = FMath::Min(PulseElapsed + InDeltaTime, PulseDuration);
	}

	ApplyMaterialParameters();

	const bool bPulseFinished = PulseDuration <= 0.f || PulseElapsed >= PulseDuration;
	if (bStopping && !bFinishBroadcasted && bPulseFinished && CurrentCoverage <= 0.002f && CurrentAlpha <= 0.002f)
	{
		CurrentCoverage = 0.f;
		CurrentAlpha = 0.f;
		CurrentIntensity = 0.f;
		ApplyMaterialParameters();
		bFinishBroadcasted = true;
		OnOverlayFinished.Broadcast(this);
	}
}

void UMA_BoostOverlayWidget::PlayBoostOverlay(FLinearColor Color, float Intensity, bool bRefresh)
{
	InitializeDynamicMaterial();

	const float ClampedIntensity = ClampBoostIntensity(Intensity);
	TargetColor = Color;
	TargetIntensity = ClampedIntensity;
	TargetCoverage = FMath::Clamp(CoverageAtIntensityOne * ClampedIntensity, 0.f, 1.f);
	TargetAlpha = FMath::Clamp(SustainAlphaAtIntensityOne * FMath::Lerp(0.8f, 1.f, (ClampedIntensity - 0.1f) / 1.9f), 0.f, 1.f);

	PulseElapsed = 0.f;
	PulseDuration = bRefresh ? RefreshPulseDuration : ActivationPulseDuration;
	PulsePeakCoverage = FMath::Clamp(
		PulseCoverageAtIntensityOne * ClampedIntensity * (bRefresh ? RefreshPulseMultiplier : 1.f),
		0.f,
		1.f
	);

	bStopping = false;
	bFinishBroadcasted = false;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(1.f);

	if (CurrentCoverage <= 0.001f)
	{
		CurrentColor = TargetColor;
		CurrentCoverage = FMath::Clamp(TargetCoverage * 0.35f, 0.f, TargetCoverage);
		CurrentAlpha = TargetAlpha * 0.65f;
		CurrentIntensity = TargetIntensity;
	}

	ApplyMaterialParameters();
}

void UMA_BoostOverlayWidget::StopBoostOverlay()
{
	bStopping = true;
	bFinishBroadcasted = false;
	TargetCoverage = 0.f;
	TargetAlpha = 0.f;
	TargetIntensity = 0.f;
	PulsePeakCoverage = 0.f;
	PulseElapsed = PulseDuration;
	ApplyMaterialParameters();
}

void UMA_BoostOverlayWidget::InitializeDynamicMaterial()
{
	if (!BorderImage || BorderMID)
	{
		return;
	}

	UMaterialInterface* SourceMaterial = Cast<UMaterialInterface>(BorderImage->GetBrush().GetResourceObject());
	if (!SourceMaterial)
	{
		SourceMaterial = FallbackBorderMaterial;
	}

	if (!SourceMaterial)
	{
		return;
	}

	BorderMID = UMaterialInstanceDynamic::Create(SourceMaterial, this);
	BorderImage->SetBrushFromMaterial(BorderMID);
}

void UMA_BoostOverlayWidget::ApplyMaterialParameters()
{
	if (!BorderMID)
	{
		InitializeDynamicMaterial();
	}

	const float PulseAlpha = ComputePulseAlpha();
	const float EffectiveCoverage = FMath::Clamp(CurrentCoverage + PulsePeakCoverage * PulseAlpha, 0.f, 1.f);
	const float EffectiveAlpha = FMath::Clamp(CurrentAlpha + PulseAlpha * 0.12f, 0.f, 1.f);
	const float EffectiveIntensity = FMath::Clamp(CurrentIntensity + PulseAlpha * 0.35f, 0.f, 2.5f);

	SetRenderOpacity(EffectiveAlpha > 0.001f ? 1.f : 0.f);

	if (!BorderMID)
	{
		return;
	}

	BorderMID->SetVectorParameterValue(ColorParameterName, CurrentColor);
	BorderMID->SetScalarParameterValue(CoverageParameterName, EffectiveCoverage);
	BorderMID->SetScalarParameterValue(PulseParameterName, PulseAlpha);
	BorderMID->SetScalarParameterValue(AlphaParameterName, EffectiveAlpha);
	BorderMID->SetScalarParameterValue(IntensityParameterName, EffectiveIntensity);
}

float UMA_BoostOverlayWidget::ComputePulseAlpha() const
{
	if (PulseDuration <= 0.f || PulseElapsed >= PulseDuration)
	{
		return 0.f;
	}

	const float Alpha = FMath::Clamp(PulseElapsed / PulseDuration, 0.f, 1.f);
	return FMath::Sin(Alpha * PI) * FMath::Pow(1.f - Alpha, 0.35f);
}
