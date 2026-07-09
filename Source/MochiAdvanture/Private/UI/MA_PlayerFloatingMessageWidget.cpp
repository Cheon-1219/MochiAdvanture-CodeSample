#include "UI/MA_PlayerFloatingMessageWidget.h"

#include "Components/TextBlock.h"

void UMA_PlayerFloatingMessageWidget::SetMessage(const FText& InMessage)
{
	if (MessageText)
	{
		MessageText->SetText(InMessage);
	}
}

void UMA_PlayerFloatingMessageWidget::SetMessageColor(const FLinearColor& InColor)
{
	if (MessageText)
	{
		MessageText->SetColorAndOpacity(InColor);
	}
}

void UMA_PlayerFloatingMessageWidget::SetSpawnWorldPos(FVector InWorldPos)
{
	SpawnWorldPos = InWorldPos;
}

void UMA_PlayerFloatingMessageWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ElapsedTime = 0.f;
	SetRenderOpacity(0.f);
}

void UMA_PlayerFloatingMessageWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ElapsedTime += InDeltaTime;

	const float FadeInAlpha = FadeInDuration > 0.f
		? FMath::Clamp(ElapsedTime / FadeInDuration, 0.f, 1.f)
		: 1.f;
	const float FadeOutStartTime = FadeInDuration + HoldDuration;
	const float FadeAlpha = FMath::Clamp((ElapsedTime - FadeOutStartTime) / FadeDuration, 0.f, 1.f);
	if (APlayerController* PC = GetOwningPlayer())
	{
		FVector2D ScreenPos = FVector2D::ZeroVector;
		const FVector CurrentWorldPos = SpawnWorldPos + FVector(0.f, 0.f, RiseWorldDistance * FadeAlpha);
		if (PC->ProjectWorldLocationToScreen(CurrentWorldPos, ScreenPos))
		{
			SetPositionInViewport(ScreenPos, true);
		}
	}
	SetRenderOpacity(FadeInAlpha * (1.f - FadeAlpha));

	if (FadeAlpha >= 1.f)
	{
		RemoveFromParent();
	}
}
