#include "Player/Effects/MA_EffectCascade.h"

#include "Player/Projectile/MA_ProjectileBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"

bool FMAEffectCascadeContext::HasTriggered(const UClass* EffectClass) const
{
	return EffectClass && TriggeredEffectClasses.ContainsByPredicate([EffectClass](const TSubclassOf<UMA_EffectBase>& TriggeredClass)
	{
		const UClass* Triggered = TriggeredClass.Get();
		return Triggered
			&& (Triggered == EffectClass
				|| Triggered->IsChildOf(EffectClass)
				|| EffectClass->IsChildOf(Triggered));
	});
}

void FMAEffectCascadeContext::AddTriggered(const UClass* EffectClass)
{
	if (!EffectClass || !EffectClass->IsChildOf(UMA_EffectBase::StaticClass()))
	{
		return;
	}

	if (!HasTriggered(EffectClass))
	{
		TriggeredEffectClasses.Add(TSubclassOf<UMA_EffectBase>(const_cast<UClass*>(EffectClass)));
	}
}

FMAEffectCascadeSource FMAEffectCascadeSource::FromProjectile(AMA_ProjectileBase* Projectile)
{
	FMAEffectCascadeSource Source;
	if (!Projectile)
	{
		return Source;
	}

	Source.World = Projectile->GetWorld();
	Source.Owner = Projectile->GetOwner();
	Source.Instigator = Projectile->GetInstigator();
	Source.Controller = Projectile->GetInstigatorController();
	Source.DamageCauser = Projectile;
	Source.SourceActor = Projectile;
	Source.Projectile = Projectile;
	Source.Effects = &Projectile->GetProjectileEffects();
	Source.CollisionProfileName = Projectile->CollisionProfileName;
	Source.SourceForward = Projectile->GetActorForwardVector();
	return Source;
}

void MAEffectCascade::DispatchHitEffects(
	const TArray<TObjectPtr<UMA_ProjectileEffect>>& Effects,
	AActor* HitActor,
	FVector EffectLocation,
	const FMAProjectileEventInfo& Info,
	const FMAEffectCascadeContext& Context,
	const FMAEffectCascadeSource& Source)
{
	if (!MAEffectCascade::CanApplyAdditionalDamage(Info.Damage))
	{
		return;
	}

	for (UMA_ProjectileEffect* Effect : Effects)
	{
		if (!Effect)
		{
			continue;
		}

		if (!Effect->CanTriggerFromContext(Context, Source))
		{
			continue;
		}

		UClass* EffectClass = Effect->GetClass();
		if (Context.HasTriggered(EffectClass))
		{
			continue;
		}

		FMAEffectCascadeContext EffectContext = Context;
		EffectContext.bTriggeredByAnotherEffect = Context.bTriggeredByAnotherEffect || !Context.TriggeredEffectClasses.IsEmpty();
		EffectContext.AddTriggered(EffectClass);

		FMAEffectCascadeSource EffectSource = Source;
		EffectSource.Effects = &Effects;
		Effect->OnProjectileHitWithSource(HitActor, EffectSource.Projectile, EffectLocation, Info, EffectContext, EffectSource);
	}
}
