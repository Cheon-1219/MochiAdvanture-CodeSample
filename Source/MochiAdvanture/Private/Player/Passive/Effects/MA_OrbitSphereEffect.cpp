#include "Player/Passive/Effects/MA_OrbitSphereEffect.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Passive/Orbit/MA_OrbitSphereActor.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

// ─────────────────────────────────────────────────────────────
//  Lifecycle
// ─────────────────────────────────────────────────────────────

void UMA_OrbitSphereEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	CachedPlayerState = Character->GetMAPlayerState();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState->OnFinalStatsChanged.AddUObject(this, &UMA_OrbitSphereEffect::HandleFinalStatsChanged);
		CurrentFinalStats = CachedPlayerState->GetFinalStats();
	}
	else
	{
		CurrentFinalStats = FMAPlayerStatSet();
		CurrentFinalStats.Damage = 1.f;
	}

	SpawnSpheres();
}

void UMA_OrbitSphereEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);

	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState = nullptr;
	}

	for (AMA_OrbitSphereActor* Sphere : SpawnedSpheres)
	{
		if (IsValid(Sphere))
		{
			Sphere->Destroy();
		}
	}
	SpawnedSpheres.Empty();

	CachedCharacter = nullptr;
}

void UMA_OrbitSphereEffect::OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character)
{
	if (!Character || SpawnedSpheres.IsEmpty()) return;

	CurrentAngle += ComputeEffectiveOrbitSpeed() * DeltaTime;
	if (CurrentAngle >= 360.f)
	{
		CurrentAngle -= 360.f;
	}

	const FVector Center = Character->GetActorLocation();
	const float AngleStep = 360.f / SpawnedSpheres.Num();
	const float EffectiveOrbitRadius = ComputeEffectiveOrbitRadius();

	for (int32 i = 0; i < SpawnedSpheres.Num(); ++i)
	{
		AMA_OrbitSphereActor* Sphere = SpawnedSpheres[i];
		if (!IsValid(Sphere)) continue;

		const float Rad = FMath::DegreesToRadians(CurrentAngle + AngleStep * i);
		const FVector Offset(FMath::Cos(Rad) * EffectiveOrbitRadius, FMath::Sin(Rad) * EffectiveOrbitRadius, 0.f);
		Sphere->SetActorLocation(Center + Offset);
	}
}

void UMA_OrbitSphereEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_OrbitSphereEffect* Other = Cast<UMA_OrbitSphereEffect>(Stack);
	if (!Other) return;

	BaseSphereCount += Other->BaseSphereCount;
	ProjectileCountReceiveMultiplier += Other->ProjectileCountReceiveMultiplier;
	BaseOrbitSpeed  += Other->BaseOrbitSpeed;
	AttackSpeedReceiveMultiplier += Other->AttackSpeedReceiveMultiplier;
	BaseOrbitRadius += Other->BaseOrbitRadius;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	BaseDamage      += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseHitCooldown  += Other->BaseHitCooldown;
	BaseSphereScale += Other->BaseSphereScale;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;
	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	RespawnSpheres();
}

// ─────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────

float UMA_OrbitSphereEffect::ComputeEffectiveCooldown() const
{
	// OrbitSpeed가 기준값(90도/초)에서 두 배가 되면 쿨다운이 절반이 된다.
	constexpr float ReferenceSpeed = 90.f;
	return BaseHitCooldown * (ReferenceSpeed / FMath::Max(ComputeEffectiveOrbitSpeed(), 1.f));
}

float UMA_OrbitSphereEffect::ComputeEffectiveOrbitSpeed() const
{
	return FMath::Max(0.f, BaseOrbitSpeed + CurrentFinalStats.AttackSpeed * AttackSpeedReceiveMultiplier);
}

float UMA_OrbitSphereEffect::ComputeEffectiveOrbitRadius() const
{
	return FMath::Max(0.f, BaseOrbitRadius + CurrentFinalStats.Range * RangeReceiveMultiplier);
}

float UMA_OrbitSphereEffect::ComputeEffectiveSphereScale() const
{
	return FMath::Max(0.f, BaseSphereScale + CurrentFinalStats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

float UMA_OrbitSphereEffect::ComputeDamage() const
{
	return BaseDamage + CurrentFinalStats.Damage * DamageReceiveMultiplier;
}

int32 UMA_OrbitSphereEffect::ComputeEffectiveSphereCount() const
{
	return FMath::Max(0, BaseSphereCount + FMath::RoundToInt(static_cast<float>(CurrentFinalStats.ProjectileCount) * ProjectileCountReceiveMultiplier));
}

void UMA_OrbitSphereEffect::RefreshSphereDamage()
{
	const float NewDamage = ComputeDamage();
	for (AMA_OrbitSphereActor* Sphere : SpawnedSpheres)
	{
		if (IsValid(Sphere))
		{
			Sphere->SetDamage(NewDamage);
		}
	}
}

void UMA_OrbitSphereEffect::RefreshSphereStats()
{
	const float NewDamage = ComputeDamage();
	const float NewCooldown = ComputeEffectiveCooldown();
	const float NewScale = ComputeEffectiveSphereScale();

	for (AMA_OrbitSphereActor* Sphere : SpawnedSpheres)
	{
		if (IsValid(Sphere))
		{
			Sphere->UpdateStats(NewDamage, NewCooldown, NewScale, bCanTriggerProjectileEffects, DamageTypeClass);
		}
	}
}

void UMA_OrbitSphereEffect::HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats)
{
	const int32 PreviousSphereCount = ComputeEffectiveSphereCount();
	CurrentFinalStats = InFinalStats;

	if (PreviousSphereCount != ComputeEffectiveSphereCount())
	{
		RespawnSpheres();
		return;
	}

	RefreshSphereStats();
}

void UMA_OrbitSphereEffect::SpawnSpheres()
{
	if (!CachedCharacter || !CachedCharacter->GetWorld()) return;

	const float EffectiveCooldown = ComputeEffectiveCooldown();
	const float SphereDamage = ComputeDamage();
	TSubclassOf<AMA_OrbitSphereActor> ClassToSpawn = SphereActorClass
		? SphereActorClass
		: TSubclassOf<AMA_OrbitSphereActor>(AMA_OrbitSphereActor::StaticClass());

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner      = CachedCharacter;
	SpawnParams.Instigator = CachedCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const int32 EffectiveSphereCount = ComputeEffectiveSphereCount();
	for (int32 i = 0; i < EffectiveSphereCount; ++i)
	{
		AMA_OrbitSphereActor* Sphere = CachedCharacter->GetWorld()->SpawnActor<AMA_OrbitSphereActor>(
			ClassToSpawn,
			FTransform(CachedCharacter->GetActorRotation(), CachedCharacter->GetActorLocation()),
			SpawnParams
		);

		if (!Sphere) continue;

		Sphere->Initialize(CachedCharacter, SphereDamage, EffectiveCooldown, ComputeEffectiveSphereScale(), bCanTriggerProjectileEffects, DamageTypeClass);
		SpawnedSpheres.Add(Sphere);
	}
}

void UMA_OrbitSphereEffect::RespawnSpheres()
{
	for (AMA_OrbitSphereActor* Sphere : SpawnedSpheres)
	{
		if (IsValid(Sphere))
		{
			Sphere->Destroy();
		}
	}
	SpawnedSpheres.Empty();

	SpawnSpheres();
}
