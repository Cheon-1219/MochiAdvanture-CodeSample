#include "Player/Projectile/Effects/MA_SplitEffect.h"

#include "Components/SphereComponent.h"
#include "Player/Projectile/MA_ProjectileBase.h"

UMA_SplitEffect::UMA_SplitEffect()
{
	bRequirePlayerDirectProjectile = true;
	bCanTriggerOtherEffects = true;
}

void UMA_SplitEffect::OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	OnProjectileHitWithSource(HitActor, Projectile, Location, Info, Context, FMAEffectCascadeSource::FromProjectile(Projectile));
}

void UMA_SplitEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Projectile;

	if (!SplitProjectileClass || SplitCount <= 0 || !Source.World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner      = Source.Owner;
	SpawnParams.Instigator = Source.Instigator;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UWorld* World = Source.World;
	const FVector SpawnLocation = HitActor ? HitActor->GetActorLocation() : Location;
	const FVector SourceForward = Source.SourceForward.IsNearlyZero() ? FVector::ForwardVector : Source.SourceForward.GetSafeNormal();
	const float BaseYaw   = SourceForward.Rotation().Yaw + 90.f;
	const float AngleStep = 360.f / SplitCount;

	const int32 SourcePierce = Info.Pierce > 0 ? Info.Pierce : FMath::Max(1, FallbackPierce);
	const float SourceRange = Info.Range > 0.f ? Info.Range : FallbackRange;
	const float SourceScale = Info.Scale > 0.f ? Info.Scale : FallbackScale;
	const float SourceProjectileSpeed = Info.ProjectileSpeed > 0.f ? Info.ProjectileSpeed : FallbackProjectileSpeed;
	const float SplitDamage = BaseDamage + Info.Damage * DamageReceiveMultiplier;

	if (!MAEffectCascade::CanApplyAdditionalDamage(SplitDamage))
	{
		return;
	}

	FMAProjectileInitParams Params;
	Params.Damage               = SplitDamage;
	Params.Pierce               = FMath::Max(1, BasePierce + FMath::RoundToInt(static_cast<float>(SourcePierce) * PierceReceiveMultiplier));
	Params.Range                = BaseRange + SourceRange * RangeReceiveMultiplier;
	Params.Scale                = BaseScale + SourceScale * ProjectileScaleReceiveMultiplier;
	Params.ProjectileSpeed      = BaseProjectileSpeed + SourceProjectileSpeed * ProjectileSpeedReceiveMultiplier;
	Params.DamageTypeClass      = DamageTypeClass;
	Params.CollisionProfileName = Source.CollisionProfileName;
	Params.EffectContext        = Context;

	if (Source.Effects && CanTriggerOtherEffects())
	{
		for (UMA_ProjectileEffect* Effect : *Source.Effects)
		{
			if (Effect && !Effect->IsA(UMA_SplitEffect::StaticClass()))
			{
				Params.Effects.Add(Effect);
			}
		}
	}

	for (int32 i = 0; i < SplitCount; ++i)
	{
		FVector Dir = SourceForward;
		if (SplitCount > 1)
		{
			const float Rad = FMath::DegreesToRadians(BaseYaw + AngleStep * i);
			Dir = FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f);
		}

		AMA_ProjectileBase* Split = World->SpawnActor<AMA_ProjectileBase>(
			SplitProjectileClass,
			FTransform(Dir.Rotation(), SpawnLocation),
			SpawnParams
		);

		if (Split)
		{
			Split->AddIgnoredActor(HitActor);
			Split->InitializeProjectile(Params);
		}
	}
}

void UMA_SplitEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_SplitEffect* Other = Cast<UMA_SplitEffect>(Stack);
	if (!Other) return;

	SplitCount      += Other->SplitCount;
	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BasePierce += Other->BasePierce;
	PierceReceiveMultiplier += Other->PierceReceiveMultiplier;
	BaseRange += Other->BaseRange;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	BaseScale += Other->BaseScale;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	BaseProjectileSpeed += Other->BaseProjectileSpeed;
	ProjectileSpeedReceiveMultiplier += Other->ProjectileSpeedReceiveMultiplier;
}
