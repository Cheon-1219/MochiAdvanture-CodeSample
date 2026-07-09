#include "Player/Passive/Effects/MA_DamageOverTimeRainPassiveEffect.h"

#include "Kismet/KismetMathLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/Arc/MA_DamageOverTimeArcProjectile.h"
#include "TimerManager.h"

static constexpr float MinDamageOverTimeRainFireInterval = 0.05f;

void UMA_DamageOverTimeRainPassiveEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	OwnerCharacter = Character;
	if (!Character) return;

	CachedPlayerState = Character->GetMAPlayerState();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState->OnFinalStatsChanged.AddUObject(this, &UMA_DamageOverTimeRainPassiveEffect::HandleFinalStatsChanged);
	}

	RefreshFireTimer(false);
}

void UMA_DamageOverTimeRainPassiveEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FireTimerHandle);
	}
	FireIntervalTimerState.Reset();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState = nullptr;
	}
	OwnerCharacter = nullptr;
}

void UMA_DamageOverTimeRainPassiveEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DamageOverTimeRainPassiveEffect* Other = Cast<UMA_DamageOverTimeRainPassiveEffect>(Stack);
	if (!Other) return;

	BaseFireRange    += Other->BaseFireRange;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	BaseFireInterval += Other->BaseFireInterval;
	AttackSpeedReceiveMultiplier += Other->AttackSpeedReceiveMultiplier;
	BaseProjectileSpeed += Other->BaseProjectileSpeed;
	ProjectileSpeedReceiveMultiplier += Other->ProjectileSpeedReceiveMultiplier;
	BaseDamage       += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseScale        += Other->BaseScale;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	BasePierce       += Other->BasePierce;
	PierceReceiveMultiplier += Other->PierceReceiveMultiplier;
	BaseProjectileCount += Other->BaseProjectileCount;
	ProjectileCountReceiveMultiplier += Other->ProjectileCountReceiveMultiplier;
	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	RefreshFireTimer(true);
}

void UMA_DamageOverTimeRainPassiveEffect::FireAtRandomLocation()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	const FMAPlayerStatSet Stats = GetCurrentStats();
	FireIntervalTimerState.MarkCycleTriggered(World, ComputeEffectiveFireInterval(Stats));

	if (!ProjectileClass) return;

	const float Damage = ComputeDamage(Stats);
	const int32 ProjectileCount = ComputeEffectiveProjectileCount(Stats);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerCharacter;
	SpawnParams.Instigator = OwnerCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	FMAProjectileInitParams Params;
	Params.Damage = Damage;
	Params.Pierce = ComputeEffectivePierce(Stats);
	Params.Range = ComputeEffectiveFireRange(Stats);
	Params.Scale = ComputeEffectiveScale(Stats);
	Params.ProjectileSpeed = ComputeEffectiveProjectileSpeed(Stats);
	Params.CollisionProfileName = FName("PlayerProjectile");

	for (int32 Index = 0; Index < ProjectileCount; ++Index)
	{
		const FVector SpawnLocation = OwnerCharacter->GetActorLocation();
		const FVector TargetLocation = GetRandomTargetLocation();
		const FVector Direction = (TargetLocation - SpawnLocation).GetSafeNormal();
		Params.TargetLocation = TargetLocation;

		AMA_DamageOverTimeArcProjectile* Projectile = World->SpawnActor<AMA_DamageOverTimeArcProjectile>(
			ProjectileClass,
			FTransform(Direction.Rotation(), SpawnLocation),
			SpawnParams
		);

		if (Projectile)
		{
			if (DamageTypeClass)
			{
				Projectile->SetDamageTypeClass(DamageTypeClass);
			}
			Projectile->InitializeProjectile(Params);
		}
	}
}

FVector UMA_DamageOverTimeRainPassiveEffect::GetRandomTargetLocation() const
{
	if (!OwnerCharacter)
	{
		return FVector::ZeroVector;
	}

	const FVector Origin = OwnerCharacter->GetActorLocation();
	const FVector2D RandomUnit = FMath::RandPointInCircle(ComputeEffectiveFireRange(GetCurrentStats()));
	return Origin + FVector(RandomUnit.X, RandomUnit.Y, 0.f);
}

void UMA_DamageOverTimeRainPassiveEffect::RefreshFireTimer(bool bPreserveProgress)
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	FTimerManager& TimerManager = World->GetTimerManager();
	const float ActualInterval = ComputeEffectiveFireInterval(GetCurrentStats());

	if (bPreserveProgress
		&& FireIntervalTimerState.HasActiveCycle()
		&& !FireIntervalTimerState.IsIntervalDifferent(ActualInterval)
		&& TimerManager.IsTimerActive(FireTimerHandle))
	{
		return;
	}

	const float FirstDelay = FireIntervalTimerState.GetFirstDelay(World, ActualInterval, bPreserveProgress);
	FireIntervalTimerState.ScheduleCycle(World, ActualInterval, bPreserveProgress);
	TimerManager.SetTimer(
		FireTimerHandle,
		this,
		&UMA_DamageOverTimeRainPassiveEffect::FireAtRandomLocation,
		ActualInterval,
		true,
		FirstDelay
	);
}

void UMA_DamageOverTimeRainPassiveEffect::HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats)
{
	(void)InFinalStats;
	RefreshFireTimer(true);
}

FMAPlayerStatSet UMA_DamageOverTimeRainPassiveEffect::GetCurrentStats() const
{
	if (CachedPlayerState)
	{
		return CachedPlayerState->GetFinalStats();
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 1.f;
	return FallbackStats;
}

float UMA_DamageOverTimeRainPassiveEffect::ComputeDamage(const FMAPlayerStatSet& Stats) const
{
	return BaseDamage + Stats.Damage * DamageReceiveMultiplier;
}

float UMA_DamageOverTimeRainPassiveEffect::ComputeEffectiveFireRange(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseFireRange + Stats.Range * RangeReceiveMultiplier);
}

float UMA_DamageOverTimeRainPassiveEffect::ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseProjectileSpeed + Stats.ProjectileSpeed * ProjectileSpeedReceiveMultiplier);
}

float UMA_DamageOverTimeRainPassiveEffect::ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseScale + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

int32 UMA_DamageOverTimeRainPassiveEffect::ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0, BasePierce + FMath::RoundToInt(static_cast<float>(Stats.Pierce) * PierceReceiveMultiplier));
}

int32 UMA_DamageOverTimeRainPassiveEffect::ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(1, BaseProjectileCount + FMath::RoundToInt(static_cast<float>(Stats.ProjectileCount) * ProjectileCountReceiveMultiplier));
}

float UMA_DamageOverTimeRainPassiveEffect::ComputeEffectiveFireInterval(const FMAPlayerStatSet& Stats) const
{
	const float AttackSpeedBonus = Stats.AttackSpeed * AttackSpeedReceiveMultiplier;
	const float IntervalDivisor = FMath::Max(1.f + AttackSpeedBonus, KINDA_SMALL_NUMBER);
	return FMath::Max(BaseFireInterval / IntervalDivisor, MinDamageOverTimeRainFireInterval);
}
