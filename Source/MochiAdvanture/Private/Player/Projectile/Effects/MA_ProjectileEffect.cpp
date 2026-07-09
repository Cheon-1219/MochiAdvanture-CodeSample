#include "Player/Projectile/Effects/MA_ProjectileEffect.h"

#include "Player/Projectile/MA_ProjectileBase.h"

float UMA_ProjectileEffect::ComputeDamageVFXScaleMultiplier(float Damage, const FMAEffectVFXDamageScaleSettings& Settings)
{
	const float SafeMinDamage = FMath::Max(0.f, Settings.MinDamage);
	const float SafeMaxDamage = FMath::Max(SafeMinDamage, Settings.MaxDamage);
	const float SafeMinScaleMultiplier = FMath::Max(0.f, Settings.MinScaleMultiplier);
	const float SafeMaxScaleMultiplier = FMath::Max(SafeMinScaleMultiplier, Settings.MaxScaleMultiplier);

	if (Damage <= SafeMinDamage || SafeMaxDamage <= SafeMinDamage + KINDA_SMALL_NUMBER)
	{
		return SafeMinScaleMultiplier;
	}
	if (Damage >= SafeMaxDamage)
	{
		return SafeMaxScaleMultiplier;
	}

	const float Alpha = (Damage - SafeMinDamage) / (SafeMaxDamage - SafeMinDamage);
	return FMath::Lerp(SafeMinScaleMultiplier, SafeMaxScaleMultiplier, Alpha);
}

FVector UMA_ProjectileEffect::ApplyDamageVFXScale(FVector BaseScale, float Damage, const FMAEffectVFXDamageScaleSettings& Settings)
{
	return BaseScale * ComputeDamageVFXScaleMultiplier(Damage, Settings);
}

void UMA_ProjectileEffect::OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	(void)Context;
	OnProjectileHit(HitActor, Projectile, Location, Info);
}

void UMA_ProjectileEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Source;
	OnProjectileHitWithContext(HitActor, Projectile, Location, Info, Context);
}

bool UMA_ProjectileEffect::CanTriggerFromContext(const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) const
{
	if (bRequirePlayerDirectProjectile)
	{
		return !Context.bTriggeredByAnotherEffect
			&& Context.TriggeredEffectClasses.IsEmpty()
			&& Source.Projectile
			&& Source.Projectile->GetSourceType() == EMAProjectileSourceType::PlayerDirect;
	}

	return true;
}

void UMA_ProjectileEffect::OnProjectileDestroyWithContext(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	(void)Context;
	OnProjectileDestroy(Projectile, Location, Info);
}

void UMA_ProjectileEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);

	const UMA_ProjectileEffect* Other = Cast<UMA_ProjectileEffect>(Stack);
	if (!Other)
	{
		return;
	}

	if (Other->FallbackPierce > 0)
	{
		FallbackPierce = Other->FallbackPierce;
	}
	if (Other->FallbackRange > 0.f)
	{
		FallbackRange = Other->FallbackRange;
	}
	if (Other->FallbackScale > 0.f)
	{
		FallbackScale = Other->FallbackScale;
	}
	if (Other->FallbackProjectileSpeed > 0.f)
	{
		FallbackProjectileSpeed = Other->FallbackProjectileSpeed;
	}
}
