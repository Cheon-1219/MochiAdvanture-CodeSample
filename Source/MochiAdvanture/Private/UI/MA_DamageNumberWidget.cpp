#include "UI/MA_DamageNumberWidget.h"
#include "Components/TextBlock.h"
#include "Contents/MA_ElementVisualData.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "GameFramework/DamageType.h"

void UMA_DamageNumberWidget::SetDamage(float Damage)
{
	if (DamageText)
	{
		DamageText->SetText(FText::AsNumber(FMath::RoundToInt(Damage)));
	}
}

void UMA_DamageNumberWidget::SetDamageScale(float Scale)
{
	DamageScale = FMath::Max(Scale, 0.f);
	ApplyDamageFontSize();
	ApplyRenderScale(InitialScaleMultiplier);
}

void UMA_DamageNumberWidget::SetDamageType(TSubclassOf<UDamageType> DamageTypeClass)
{
	ApplyDamageTextColor(DamageTypeClass);
}

void UMA_DamageNumberWidget::CacheBaseDamageTextFont()
{
	if (bHasBaseDamageTextFont || !DamageText)
	{
		return;
	}

	BaseDamageTextFont = DamageText->GetFont();
	bHasBaseDamageTextFont = true;
}

void UMA_DamageNumberWidget::ApplyDamageFontSize()
{
	if (!DamageText)
	{
		return;
	}

	CacheBaseDamageTextFont();
	if (!bHasBaseDamageTextFont)
	{
		return;
	}

	FSlateFontInfo ScaledFont = BaseDamageTextFont;
	ScaledFont.Size = FMath::Max(FMath::RoundToInt(static_cast<float>(BaseDamageTextFont.Size) * DamageScale), 1);
	DamageText->SetFont(ScaledFont);
}

void UMA_DamageNumberWidget::ApplyDamageTextColor(TSubclassOf<UDamageType> DamageTypeClass)
{
	if (DamageText)
	{
		DamageText->SetColorAndOpacity(FSlateColor(ResolveDamageTextColor(DamageTypeClass)));
	}
}

FLinearColor UMA_DamageNumberWidget::ResolveDamageTextColor(TSubclassOf<UDamageType> DamageTypeClass) const
{
	if (!DamageTypeClass)
	{
		return DefaultTextColor;
	}

	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		static bool bTriedLoadElementVisualData = false;
		static TWeakObjectPtr<UMA_ElementVisualData> CachedElementVisualData;

		const UMA_ElementVisualData* ElementData = CachedElementVisualData.Get();
		if (!ElementData && !bTriedLoadElementVisualData)
		{
			bTriedLoadElementVisualData = true;
			ElementData = Settings->ElementVisualData.LoadSynchronous();
			CachedElementVisualData = const_cast<UMA_ElementVisualData*>(ElementData);
		}

		if (ElementData)
		{
			FLinearColor ElementColor = DefaultTextColor;
			if (ElementData->TryGetColorForDamageType(DamageTypeClass, ElementColor))
			{
				return ElementColor;
			}
		}
	}

	for (const FMA_DamageNumberColorRule& Rule : DamageTypeTextColors)
	{
		if (Rule.DamageTypeClass && DamageTypeClass->IsChildOf(Rule.DamageTypeClass))
		{
			return Rule.TextColor;
		}
	}

	return DefaultTextColor;
}

void UMA_DamageNumberWidget::ApplyRenderScale(float ScaleMultiplier)
{
	const float RenderScale = FMath::Max(ScaleMultiplier, 0.f);
	SetRenderScale(FVector2D(RenderScale, RenderScale));
}

void UMA_DamageNumberWidget::SetSpawnWorldPos(FVector InWorldPos)
{
	SpawnWorldPos = InWorldPos;

	// 화면 공간 초기 속도 설정 (Y 음수 = 위쪽)
	const float InitialVelocityXMin = FMath::Min(MinInitialScreenVelocityX, MaxInitialScreenVelocityX);
	const float InitialVelocityXMax = FMath::Max(MinInitialScreenVelocityX, MaxInitialScreenVelocityX);
	ScreenVelocity = FVector2D(
		FMath::FRandRange(InitialVelocityXMin, InitialVelocityXMax),
		FMath::FRandRange(-160.f, -80.f)
	);
}

void UMA_DamageNumberWidget::UpdateScreenPosition()
{
	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
		PC->ProjectWorldLocationToScreen(SpawnWorldPos, BaseScreenPos);
	}

	SetPositionInViewport(BaseScreenPos + ScreenOffset, true);
}

void UMA_DamageNumberWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyDamageFontSize();

	const float AppearDelayMin = FMath::Min(MinAppearDelay, MaxAppearDelay);
	const float AppearDelayMax = FMath::Max(MinAppearDelay, MaxAppearDelay);
	AppearDelay = FMath::FRandRange(AppearDelayMin, AppearDelayMax);

	const float LifetimeMultiplierMin = FMath::Min(MinLifetimeRandomMultiplier, MaxLifetimeRandomMultiplier);
	const float LifetimeMultiplierMax = FMath::Max(MinLifetimeRandomMultiplier, MaxLifetimeRandomMultiplier);
	LifetimeRandomMultiplier = FMath::FRandRange(LifetimeMultiplierMin, LifetimeMultiplierMax);
	SetRenderOpacity(0.f);

	UpdateScreenPosition();
}

void UMA_DamageNumberWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ElapsedTime += InDeltaTime;

	if (ElapsedTime < AppearDelay)
	{
		SetRenderOpacity(0.f);
		UpdateScreenPosition();
		return;
	}

	const float PreviousElapsedTime = ElapsedTime - InDeltaTime;
	const float VisibleDeltaTime = PreviousElapsedTime < AppearDelay
		? FMath::Max(ElapsedTime - AppearDelay, 0.f)
		: InDeltaTime;
	VisibleElapsedTime += VisibleDeltaTime;

	// 화면 공간에서 중력 적용
	ScreenVelocity.Y += ScreenGravity * VisibleDeltaTime;
	ScreenOffset += ScreenVelocity * VisibleDeltaTime;

	UpdateScreenPosition();

	const float Lifetime = FMath::Max((BaseLifetime + (DamageScale - 1.0f) * LifetimePerScale) * LifetimeRandomMultiplier, KINDA_SMALL_NUMBER);
	const float ScaleProgress = FMath::Clamp(VisibleElapsedTime / Lifetime, 0.f, 1.f);
	const float EasedScaleProgress = FMath::InterpEaseOut(
		0.f,
		1.f,
		ScaleProgress,
		FMath::Max(ScaleShrinkEaseExponent, KINDA_SMALL_NUMBER)
	);
	ApplyRenderScale(FMath::Lerp(InitialScaleMultiplier, FinalScaleMultiplier, EasedScaleProgress));

	const float ClampedFadeStartRatio = FMath::Clamp(FadeStartRatio, 0.f, 0.99f);
	const float FadeStartTime = Lifetime * ClampedFadeStartRatio;

	if (VisibleElapsedTime > FadeStartTime)
	{
		const float FadeAlpha = 1.0f - (VisibleElapsedTime - FadeStartTime) / (Lifetime - FadeStartTime);
		SetRenderOpacity(FMath::Clamp(FadeAlpha, 0.0f, 1.0f));
	}
	else
	{
		SetRenderOpacity(1.f);
	}

	if (VisibleElapsedTime >= Lifetime)
	{
		RemoveFromParent();
	}
}
