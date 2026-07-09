#include "Player/Projectile/Effects/MA_DestroyExplosionEffect.h"

#include "Interface/MA_DamagableInterface.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utility/MA_CollisionChannels.h"

void UMA_DestroyExplosionEffect::OnProjectileDestroyWithContext(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	if (!Projectile)
	{
		return;
	}

	const float MaxExplosionDamage = ComputeMaxExplosionDamage(Info);
	if (!MAEffectCascade::CanApplyAdditionalDamage(MaxExplosionDamage))
	{
		return;
	}

	const FVector DestroyLocation = Location;
	const float EffectiveExplosionRadius = ComputeEffectiveExplosionRadius(Info);

	if (ExplosionVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			Projectile->GetWorld(),
			ExplosionVFX,
			DestroyLocation,
			FRotator::ZeroRotator,
			ExplosionVFXScale
		);
	}

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

	TArray<AActor*> IgnoredActors;
	if (AActor* Owner = Projectile->GetOwner())
	{
		IgnoredActors.Add(Owner);
	}
	if (APawn* Instigator = Projectile->GetInstigator())
	{
		IgnoredActors.AddUnique(Instigator);
	}

	TArray<AActor*> OverlapActors;
	UKismetSystemLibrary::SphereOverlapActors(
		Projectile->GetWorld(),
		DestroyLocation,
		EffectiveExplosionRadius,
		ObjectTypes,
		nullptr,
		IgnoredActors,
		OverlapActors
	);

	AController* InstigatorController = Projectile->GetInstigator()
		? Projectile->GetInstigator()->GetController()
		: nullptr;
	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	AMA_PlayerStateBase* InstigatorPlayerState = nullptr;
	if (const AMA_CharacterBase* InstigatorCharacter = Cast<AMA_CharacterBase>(Projectile->GetInstigator()))
	{
		InstigatorPlayerState = InstigatorCharacter->GetMAPlayerState();
	}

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

		float FinalDamage = MaxExplosionDamage;
		if (FalloffExponent > 0.f && EffectiveExplosionRadius > 0.f)
		{
			const float Distance = FVector::Dist(DestroyLocation, Target->GetActorLocation());
			const float NormalizedDist = FMath::Clamp(Distance / EffectiveExplosionRadius, 0.f, 1.f);
			const float Falloff = 1.f - FMath::Pow(NormalizedDist, FalloffExponent);
			FinalDamage *= Falloff;
		}

		if (!MAEffectCascade::CanApplyAdditionalDamage(FinalDamage))
		{
			continue;
		}

		const float DamageToApply = (DamageTypeClass && InstigatorPlayerState)
			? InstigatorPlayerState->ApplyDamageTypeScale(FinalDamage, DamageTypeClass)
			: FinalDamage;
		if (!MAEffectCascade::CanApplyAdditionalDamage(DamageToApply))
		{
			continue;
		}

		const FVector ShotDirection = (Target->GetActorLocation() - DestroyLocation).GetSafeNormal();
		FHitResult HitResult;
		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
			Target,
			DamageToApply,
			ShotDirection,
			HitResult,
			InstigatorController,
			Projectile,
			EffectiveDamageType
		);

		if (AppliedDamage > 0.f && CanTriggerOtherEffects())
		{
			FMAProjectileEventInfo ExplosionInfo = Info;
			ExplosionInfo.Damage = AppliedDamage;
			Projectile->DispatchHitEffects(Target, Target->GetActorLocation(), ExplosionInfo, Context);
		}
	}
}

void UMA_DestroyExplosionEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DestroyExplosionEffect* ExplosionStack = Cast<UMA_DestroyExplosionEffect>(Stack);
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
	if (ExplosionStack->DamageTypeClass)
	{
		DamageTypeClass = ExplosionStack->DamageTypeClass;
	}
}

float UMA_DestroyExplosionEffect::ComputeMaxExplosionDamage(const FMAProjectileEventInfo& Info) const
{
	return BaseDamage + Info.Damage * DamageReceiveMultiplier;
}

float UMA_DestroyExplosionEffect::ComputeEffectiveExplosionRadius(const FMAProjectileEventInfo& Info) const
{
	const float SourceScale = Info.Scale > 0.f ? Info.Scale : FallbackScale;
	return FMath::Max(0.f, BaseExplosionRadius + FMath::Max(0.f, SourceScale) * ProjectileScaleReceiveMultiplier);
}
