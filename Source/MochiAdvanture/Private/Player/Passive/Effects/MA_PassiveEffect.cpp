#include "Player/Passive/Effects/MA_PassiveEffect.h"

#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "UI/MA_PlayerHUD.h"

FMAStatScaleModifier UMA_PassiveEffect::BuildScaleModifierFromBoost(const FMAStatModifier& BoostModifier)
{
	FMAStatScaleModifier ScaleModifier;
	ScaleModifier.MaxHealthScale = BoostModifier.MaxHealthAdd;
	ScaleModifier.DamageScale = BoostModifier.DamageAdd;
	ScaleModifier.AttackSpeedScale = BoostModifier.AttackSpeedAdd;
	ScaleModifier.SkillCooldownScale = BoostModifier.SkillCooldownAdd;
	ScaleModifier.ProjectileSpeedScale = BoostModifier.ProjectileSpeedAdd;
	ScaleModifier.RangeScale = BoostModifier.RangeAdd;
	ScaleModifier.SpreadAngleScale = BoostModifier.SpreadAngleAdd;
	ScaleModifier.MaxSpeedScale = BoostModifier.MaxSpeedAdd;
	ScaleModifier.ProjectileScaleScale = BoostModifier.ProjectileScaleAdd;
	return ScaleModifier;
}

FMAStatScaleModifier UMA_PassiveEffect::BuildInverseScaleModifierFromBoost(const FMAStatModifier& BoostModifier)
{
	FMAStatScaleModifier ScaleModifier;
	ScaleModifier.MaxHealthScale = -BoostModifier.MaxHealthAdd;
	ScaleModifier.DamageScale = -BoostModifier.DamageAdd;
	ScaleModifier.AttackSpeedScale = -BoostModifier.AttackSpeedAdd;
	ScaleModifier.SkillCooldownScale = -BoostModifier.SkillCooldownAdd;
	ScaleModifier.ProjectileSpeedScale = -BoostModifier.ProjectileSpeedAdd;
	ScaleModifier.RangeScale = -BoostModifier.RangeAdd;
	ScaleModifier.SpreadAngleScale = -BoostModifier.SpreadAngleAdd;
	ScaleModifier.MaxSpeedScale = -BoostModifier.MaxSpeedAdd;
	ScaleModifier.ProjectileScaleScale = -BoostModifier.ProjectileScaleAdd;
	return ScaleModifier;
}

FMAStatModifier UMA_PassiveEffect::BuildFlatIntegerModifierFromBoost(const FMAStatModifier& BoostModifier, int32 Sign)
{
	const int32 Direction = Sign < 0 ? -1 : 1;

	FMAStatModifier Modifier;
	Modifier.ProjectileCountAdd = BoostModifier.ProjectileCountAdd * Direction;
	Modifier.PierceAdd = BoostModifier.PierceAdd * Direction;
	return Modifier;
}

bool UMA_PassiveEffect::HasFlatIntegerModifier(const FMAStatModifier& BoostModifier)
{
	return BoostModifier.ProjectileCountAdd != 0 || BoostModifier.PierceAdd != 0;
}

FName UMA_PassiveEffect::GetBoostOverlayKey() const
{
	return SourceEffectTag.IsValid() ? SourceEffectTag.GetTagName() : GetClass()->GetFName();
}

void UMA_PassiveEffect::MergeBoostOverlaySettings(FMA_BoostOverlaySettings& Target, const FMA_BoostOverlaySettings& Source)
{
	const bool bHasCustomOverlayColor = !Source.OverlayColor.Equals(FLinearColor::White);
	const bool bHasCustomOverlayIntensity = !FMath::IsNearlyEqual(Source.OverlayIntensity, 1.f);
	const bool bHasOverlaySettings = Source.OverlayWidgetClass || bHasCustomOverlayColor || bHasCustomOverlayIntensity;
	if (!bHasOverlaySettings)
	{
		return;
	}

	if (Source.OverlayWidgetClass)
	{
		Target.OverlayWidgetClass = Source.OverlayWidgetClass;
	}

	if (Source.OverlayWidgetClass || bHasCustomOverlayColor || Source.OverlayIntensity >= Target.OverlayIntensity)
	{
		Target.OverlayColor = Source.OverlayColor;
	}

	Target.OverlayIntensity = FMath::Clamp(Target.OverlayIntensity + Source.OverlayIntensity, 0.1f, 2.f);
}

void UMA_PassiveEffect::PlayBoostOverlay(AMA_CharacterBase* Character, FName EffectKey, const FMA_BoostOverlaySettings& Settings, bool bRefresh) const
{
	if (!Character || EffectKey.IsNone() || !Settings.OverlayWidgetClass)
	{
		return;
	}

	AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Character->GetController());
	if (!PC)
	{
		PC = Cast<AMA_PlayerControllerBase>(UGameplayStatics::GetPlayerController(Character, 0));
	}

	if (!PC)
	{
		return;
	}

	if (UMA_PlayerHUD* HUD = PC->GetPlayerHUD())
	{
		HUD->PlayBoostOverlay(EffectKey, Settings.OverlayWidgetClass, Settings.OverlayColor, Settings.OverlayIntensity, bRefresh);
	}
}

void UMA_PassiveEffect::StopBoostOverlay(AMA_CharacterBase* Character, FName EffectKey) const
{
	if (!Character || EffectKey.IsNone())
	{
		return;
	}

	AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Character->GetController());
	if (!PC)
	{
		PC = Cast<AMA_PlayerControllerBase>(UGameplayStatics::GetPlayerController(Character, 0));
	}

	if (!PC)
	{
		return;
	}

	if (UMA_PlayerHUD* HUD = PC->GetPlayerHUD())
	{
		HUD->StopBoostOverlay(EffectKey);
	}
}
