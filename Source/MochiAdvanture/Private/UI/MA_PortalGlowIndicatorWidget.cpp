#include "UI/MA_PortalGlowIndicatorWidget.h"

#include "Components/Image.h"

void UMA_PortalGlowIndicatorWidget::SetGlowColorAndOpacity(FLinearColor InColor, float InOpacity)
{
	const float ClampedOpacity = FMath::Clamp(InOpacity, 0.f, 1.f);
	const bool bHasLayeredGlow = GlowOuterImage || GlowCoreImage || GlowStreakImage;

	auto ApplyColor = [InColor, ClampedOpacity](UImage* Image, float OpacityScale)
	{
		if (!Image)
		{
			return;
		}

		FLinearColor ImageColor = InColor;
		ImageColor.A = FMath::Clamp(ClampedOpacity * OpacityScale, 0.f, 1.f);
		Image->SetColorAndOpacity(ImageColor);
	};

	if (bHasLayeredGlow)
	{
		ApplyColor(GlowOuterImage, 0.65f);
		ApplyColor(GlowCoreImage, 1.0f);
		ApplyColor(GlowStreakImage, 0.35f);
	}
	else
	{
		ApplyColor(GlowImage, 1.0f);
	}
}
