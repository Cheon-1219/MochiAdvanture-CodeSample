#include "Player/Projectile/Effects/MA_ExplosionEffect.h"

#include "Interface/MA_DamagableInterface.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utility/MA_CollisionChannels.h"

void UMA_ExplosionEffect::OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	OnProjectileHitWithSource(HitActor, Projectile, Location, Info, Context, FMAEffectCascadeSource::FromProjectile(Projectile));
}

void UMA_ExplosionEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Projectile;

	if (!HitActor || !Source.World)
	{
		return;
	}

	const float MaxExplosionDamage = ComputeMaxExplosionDamage(Info);
	if (!MAEffectCascade::CanApplyAdditionalDamage(MaxExplosionDamage))
	{
		return;
	}

	const FVector ExplosionOrigin = Location;
	const float EffectiveExplosionRadius = ComputeEffectiveExplosionRadius(Info);

	if (ExplosionVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			Source.World,
			ExplosionVFX,
			ExplosionOrigin,
			FRotator::ZeroRotator,
			UMA_ProjectileEffect::ApplyDamageVFXScale(ExplosionVFXScale, MaxExplosionDamage, DamageVFXScaleSettings)
		);
	}

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

	// 투사체 소유자는 폭발 데미지에서 제외
	TArray<AActor*> IgnoredActors;
	if (AActor* Owner = Source.Owner)
	{
		IgnoredActors.Add(Owner);
	}
	if (APawn* Instigator = Source.Instigator)
	{
		IgnoredActors.AddUnique(Instigator);
	}

	// 폭발 범위 내 AI 탐색 (직접 피격 대상 포함)
	TArray<AActor*> OverlapActors;
	UKismetSystemLibrary::SphereOverlapActors(
		Source.World,
		ExplosionOrigin,
		EffectiveExplosionRadius,
		ObjectTypes,
		nullptr,
		IgnoredActors,
		OverlapActors
	);

	// 직접 피격 대상도 폭발 데미지를 받아야 하므로 목록에 추가
	OverlapActors.AddUnique(HitActor);

	for (AActor* Target : OverlapActors)
	{
		if (!Target || !Target->Implements<UMA_DamagableInterface>())
		{
			continue;
		}

		if (!IMA_DamagableInterface::Execute_IsAlive(Target))
		{
			continue;
		}

		// 거리 기반 감쇠 계산 (FalloffExponent == 0이면 균일 데미지)
		float FinalDamage = MaxExplosionDamage;
		if (FalloffExponent > 0.f && EffectiveExplosionRadius > 0.f)
		{
			const float Distance = FVector::Dist(ExplosionOrigin, Target->GetActorLocation());
			const float NormalizedDist = FMath::Clamp(Distance / EffectiveExplosionRadius, 0.f, 1.f);
			const float Falloff = 1.f - FMath::Pow(NormalizedDist, FalloffExponent);
			FinalDamage *= Falloff;
		}

		if (!MAEffectCascade::CanApplyAdditionalDamage(FinalDamage))
		{
			continue;
		}

		const FVector ShotDirection = (Target->GetActorLocation() - ExplosionOrigin).GetSafeNormal();
		FHitResult HitResult;
		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
			Target,
			FinalDamage,
			ShotDirection,
			HitResult,
			Source.Controller,
			Source.DamageCauser ? Source.DamageCauser : Source.SourceActor,
			UDamageType::StaticClass()
		);

		if (AppliedDamage > 0.f && Source.Effects && CanTriggerOtherEffects())
		{
			FMAProjectileEventInfo ExplosionInfo = Info;
			ExplosionInfo.Damage = AppliedDamage;
			MAEffectCascade::DispatchHitEffects(*Source.Effects, Target, Target->GetActorLocation(), ExplosionInfo, Context, Source);
		}
	}
}

void UMA_ExplosionEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_ExplosionEffect* ExplosionStack = Cast<UMA_ExplosionEffect>(Stack);
	if (!ExplosionStack)
	{
		return;
	}

	BaseExplosionRadius += ExplosionStack->BaseExplosionRadius;
	ProjectileScaleReceiveMultiplier += ExplosionStack->ProjectileScaleReceiveMultiplier;
	BaseDamage += ExplosionStack->BaseDamage;
	DamageReceiveMultiplier = FMath::Clamp(DamageReceiveMultiplier + ExplosionStack->DamageReceiveMultiplier, 0.f, 5.f);
	FalloffExponent = ExplosionStack->FalloffExponent;
	ExplosionVFXScale += ExplosionStack->ExplosionVFXScale;
	DamageVFXScaleSettings = ExplosionStack->DamageVFXScaleSettings;
}

float UMA_ExplosionEffect::ComputeMaxExplosionDamage(const FMAProjectileEventInfo& Info) const
{
	return BaseDamage + Info.Damage * DamageReceiveMultiplier;
}

float UMA_ExplosionEffect::ComputeEffectiveExplosionRadius(const FMAProjectileEventInfo& Info) const
{
	const float SourceScale = Info.Scale > 0.f ? Info.Scale : FallbackScale;
	return FMath::Max(0.f, BaseExplosionRadius + FMath::Max(0.f, SourceScale) * ProjectileScaleReceiveMultiplier);
}
