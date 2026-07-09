#include "UI/MA_EnemyHealthBarWidget.h"
#include "Components/ProgressBar.h"

void UMA_EnemyHealthBarWidget::CacheInitialVisuals()
{
	if (bCachedInitialVisuals)
	{
		return;
	}

	if (HealthBar)
	{
		InitialHealthBarColor = HealthBar->GetFillColorAndOpacity();
	}

	if (DelayedHealthBar)
	{
		InitialDelayedHealthBarColor = DelayedHealthBar->GetFillColorAndOpacity();
	}

	bCachedInitialVisuals = true;
}

void UMA_EnemyHealthBarWidget::RestoreBaseVisuals()
{
	CacheInitialVisuals();

	SetRenderOpacity(1.f);
	SetRenderScale(FVector2D::UnitVector);
	SetRenderTranslation(FVector2D::ZeroVector);
	SetBarFillColor(InitialHealthBarColor, InitialDelayedHealthBarColor);
}

void UMA_EnemyHealthBarWidget::SetBarFillColor(const FLinearColor& InHealthColor, const FLinearColor& InDelayedColor)
{
	if (HealthBar)
	{
		HealthBar->SetFillColorAndOpacity(InHealthColor);
	}

	if (DelayedHealthBar)
	{
		DelayedHealthBar->SetFillColorAndOpacity(InDelayedColor);
	}
}

void UMA_EnemyHealthBarWidget::UpdateHealth(float Current, float Max)
{
	if (Max <= 0.f) return;

	// 페이드/사망 연출 중이었으면 즉시 복원
	bFadingOut = false;
	FadeElapsed = 0.f;
	bDeathAnimating = false;
	DeathElapsed = 0.f;
	RestoreBaseVisuals();

	TargetPercent = FMath::Clamp(Current / Max, 0.f, 1.f);

	if (HealthBar)
	{
		HealthBar->SetPercent(TargetPercent);
	}
}

void UMA_EnemyHealthBarWidget::StartFadeOut()
{
	if (bDeathAnimating)
	{
		return;
	}

	bFadingOut  = true;
	FadeElapsed = 0.f;
}

void UMA_EnemyHealthBarWidget::PlayDeathAnimation()
{
	CacheInitialVisuals();

	bFadingOut = false;
	FadeElapsed = 0.f;
	bDeathAnimating = true;
	DeathElapsed = 0.f;
	TargetPercent = 0.f;
	DelayedPercent = 0.f;

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetRenderOpacity(1.f);
	SetRenderScale(FVector2D::UnitVector);
	SetRenderTranslation(FVector2D::ZeroVector);

	if (HealthBar)
	{
		HealthBar->SetPercent(0.f);
	}

	if (DelayedHealthBar)
	{
		DelayedHealthBar->SetPercent(0.f);
	}

	SetBarFillColor(DeathFlashColor, DeathFlashColor);
}

void UMA_EnemyHealthBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bDeathAnimating)
	{
		DeathElapsed += InDeltaTime;
		const float Duration = FMath::Max(DeathAnimationDuration, KINDA_SMALL_NUMBER);
		const float Alpha = FMath::Clamp(DeathElapsed / Duration, 0.f, 1.f);
		const float PopEndAlpha = FMath::Clamp(DeathPopEndAlpha, 0.01f, 0.85f);
		const float CollapseStartAlpha = FMath::Clamp(DeathCollapseStartAlpha, PopEndAlpha + 0.01f, 0.95f);

		FVector2D NewScale = FVector2D::UnitVector;
		float Opacity = 1.f;
		float DropAlpha = 0.f;

		if (Alpha < PopEndAlpha)
		{
			const float PopAlpha = Alpha / PopEndAlpha;
			const float EasedPop = FMath::InterpEaseOut(0.f, 1.f, PopAlpha, DeathPopEasePower);
			NewScale = FMath::Lerp(FVector2D::UnitVector, DeathPopScale, EasedPop);
		}
		else if (Alpha < CollapseStartAlpha)
		{
			const float HoldAlpha = (Alpha - PopEndAlpha) / (CollapseStartAlpha - PopEndAlpha);
			const float EasedHold = FMath::InterpEaseOut(0.f, 1.f, HoldAlpha, DeathHoldEasePower);
			NewScale = FMath::Lerp(DeathPopScale, DeathHoldScale, EasedHold);
		}
		else
		{
			const float CollapseAlpha = (Alpha - CollapseStartAlpha) / (1.f - CollapseStartAlpha);
			const float EasedCollapse = FMath::InterpEaseIn(0.f, 1.f, CollapseAlpha, DeathCollapseEasePower);
			NewScale = FMath::Lerp(DeathHoldScale, DeathCollapseScale, EasedCollapse);
			Opacity = 1.f - EasedCollapse;
			DropAlpha = EasedCollapse;
		}

		const float FlashAlpha = FMath::Clamp(1.f - Alpha / FMath::Max(DeathFlashEndAlpha, KINDA_SMALL_NUMBER), 0.f, 1.f);
		const FLinearColor HealthColor = FLinearColor::LerpUsingHSV(InitialHealthBarColor, DeathFlashColor, FlashAlpha);
		const FLinearColor DelayedColor = FLinearColor::LerpUsingHSV(InitialDelayedHealthBarColor, DeathFlashColor, FlashAlpha);

		SetRenderScale(NewScale);
		SetRenderOpacity(Opacity);
		SetRenderTranslation(FVector2D(0.f, DeathDropDistance * DropAlpha));
		SetBarFillColor(HealthColor, DelayedColor);

		if (DeathElapsed >= Duration)
		{
			bDeathAnimating = false;
			RestoreBaseVisuals();
			SetVisibility(ESlateVisibility::Collapsed);
		}

		return;
	}

	// 잔상 바 추적
	if (DelayedHealthBar && !FMath::IsNearlyEqual(DelayedPercent, TargetPercent, DelayedPercentSnapTolerance))
	{
		DelayedPercent = FMath::FInterpTo(DelayedPercent, TargetPercent, InDeltaTime, DrainSpeed);
		if (FMath::IsNearlyEqual(DelayedPercent, TargetPercent, DelayedPercentSnapTolerance))
		{
			DelayedPercent = TargetPercent;
		}
		DelayedHealthBar->SetPercent(DelayedPercent);
	}

	// 페이드 아웃
	if (!bFadingOut) return;

	FadeElapsed += InDeltaTime;
	const float Alpha = 1.f - FMath::Clamp(FadeElapsed / FadeOutDuration, 0.f, 1.f);
	SetRenderOpacity(Alpha);

	if (FadeElapsed >= FadeOutDuration)
	{
		bFadingOut = false;
		SetVisibility(ESlateVisibility::Collapsed);
	}
}
