#include "Player/Projectile/Arc/MA_DamageOverTimeArcProjectile.h"

#include "Contents/MA_DamageOverTimeActor.h"
#include "Engine/World.h"

void AMA_DamageOverTimeArcProjectile::SetDamageTypeClass(TSubclassOf<UDamageType> InDamageTypeClass)
{
	DamageOverTimeDamageTypeClass = InDamageTypeClass;
}

void AMA_DamageOverTimeArcProjectile::ApplyImpactEffect()
{
	if (!DamageOverTimeActorClass)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, TargetLocation);
	AMA_DamageOverTimeActor* DamageOverTimeActor = World->SpawnActorDeferred<AMA_DamageOverTimeActor>(
		DamageOverTimeActorClass,
		SpawnTransform,
		GetOwner(),
		GetInstigator(),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (!DamageOverTimeActor)
	{
		return;
	}

	const float DamageRadius = TelegraphBaseSize * Scale;

	DamageOverTimeActor->AddIgnoredActor(GetInstigator());
	DamageOverTimeActor->InitializeDamageOverTime(
		Damage,
		DamageInterval,
		DamageRadius,
		DamageDuration,
		DamageOverTimeDamageTypeClass ? DamageOverTimeDamageTypeClass : DamageTypeClass,
		GetDamageTargetPolicy()
	);
	DamageOverTimeActor->FinishSpawning(SpawnTransform);
}
