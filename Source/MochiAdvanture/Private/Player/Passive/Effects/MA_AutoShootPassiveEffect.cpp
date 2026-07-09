#include "Player/Passive/Effects/MA_AutoShootPassiveEffect.h"

#include "Interface/MA_DamagableInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"

static constexpr float MinFireInterval = 0.5f;

void UMA_AutoShootPassiveEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	OwnerCharacter = Character;
	if (!Character) return;

	CachedPlayerState = Character->GetMAPlayerState();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState->OnFinalStatsChanged.AddUObject(this, &UMA_AutoShootPassiveEffect::HandleFinalStatsChanged);
	}

	RefreshFireTimer(false);
}

void UMA_AutoShootPassiveEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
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

void UMA_AutoShootPassiveEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_AutoShootPassiveEffect* Other = Cast<UMA_AutoShootPassiveEffect>(Stack);
	if (!Other) return;

	BaseDamage       += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseScale        += Other->BaseScale;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	BaseRange        += Other->BaseRange;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	BaseProjectileSpeed += Other->BaseProjectileSpeed;
	ProjectileSpeedReceiveMultiplier += Other->ProjectileSpeedReceiveMultiplier;
	BasePierce       += Other->BasePierce;
	PierceReceiveMultiplier += Other->PierceReceiveMultiplier;
	BaseProjectileCount += Other->BaseProjectileCount;
	ProjectileCountReceiveMultiplier += Other->ProjectileCountReceiveMultiplier;
	BaseSpreadAngle  += Other->BaseSpreadAngle;
	SpreadAngleReceiveMultiplier += Other->SpreadAngleReceiveMultiplier;
	AttackSpeedReceiveMultiplier += Other->AttackSpeedReceiveMultiplier;
	BaseFireInterval += Other->BaseFireInterval;
	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;

	RefreshFireTimer(true);
}

void UMA_AutoShootPassiveEffect::FireAtNearestEnemy()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	const FMAPlayerStatSet Stats = GetCurrentStats();
	FireIntervalTimerState.MarkCycleTriggered(World, ComputeEffectiveFireInterval(Stats));

	if (!ProjectileClass) return;

	AActor* Target = FindNearestEnemy();
	if (!Target) return;

	const float Damage = ComputeDamage(Stats);
	const float EffectiveRange = ComputeEffectiveRange(Stats);
	const int32 ProjectileCount = ComputeEffectiveProjectileCount(Stats);
	const float EffectiveSpreadAngle = ComputeEffectiveSpreadAngle(Stats);

	const FVector SpawnLocation = OwnerCharacter->GetActorLocation();
	const FVector Direction = (Target->GetActorLocation() - SpawnLocation).GetSafeNormal();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner      = OwnerCharacter;
	SpawnParams.Instigator = OwnerCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	FMAProjectileInitParams Params;
	Params.Damage               = Damage;
	Params.Pierce               = ComputeEffectivePierce(Stats);
	Params.Range                = EffectiveRange;
	Params.Scale                = ComputeEffectiveScale(Stats);
	Params.ProjectileSpeed      = ComputeEffectiveProjectileSpeed(Stats);
	Params.CollisionProfileName = FName("PlayerProjectile");
	if (bCanTriggerProjectileEffects)
	{
		if (UMA_CombatComponent* CombatComponent = OwnerCharacter->GetMACombatComponent())
		{
			Params.Effects = CombatComponent->GetActiveProjectileEffects();
		}
	}

	for (int32 Index = 0; Index < ProjectileCount; ++Index)
	{
		float OffsetYaw = 0.f;
		if (ProjectileCount > 1)
		{
			const float Step = EffectiveSpreadAngle / static_cast<float>(ProjectileCount);
			OffsetYaw = -EffectiveSpreadAngle * 0.5f + Step * (static_cast<float>(Index) + 0.5f);
		}

		const FVector FinalDirection = FRotator(0.f, OffsetYaw, 0.f).RotateVector(Direction);
		AMA_ProjectileBase* Projectile = World->SpawnActor<AMA_ProjectileBase>(
			ProjectileClass,
			FTransform(FinalDirection.Rotation(), SpawnLocation),
			SpawnParams
		);

		if (Projectile)
		{
			Projectile->InitializeProjectile(Params);
		}
	}
}

AActor* UMA_AutoShootPassiveEffect::FindNearestEnemy() const
{
	if (!OwnerCharacter) return nullptr;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return nullptr;

	const FVector Origin = OwnerCharacter->GetActorLocation();

	TArray<AActor*> OverlappedActors;
	UKismetSystemLibrary::SphereOverlapActors(
		OwnerCharacter,
		Origin,
		ComputeEffectiveRange(GetCurrentStats()),
		TArray<TEnumAsByte<EObjectTypeQuery>>{ UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter) },
		nullptr,
		TArray<AActor*>{ OwnerCharacter },
		OverlappedActors
	);

	AActor* NearestEnemy = nullptr;
	float NearestDistSq = FLT_MAX;

	for (AActor* Actor : OverlappedActors)
	{
		if (!Actor || !Actor->Implements<UMA_DamagableInterface>()) continue;
		if (!IMA_DamagableInterface::Execute_IsAlive(Actor)) continue;

		const float DistSq = FVector::DistSquared(Origin, Actor->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			NearestEnemy  = Actor;
		}
	}

	return NearestEnemy;
}

void UMA_AutoShootPassiveEffect::HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats)
{
	(void)InFinalStats;
	RefreshFireTimer(true);
}

void UMA_AutoShootPassiveEffect::RefreshFireTimer(bool bPreserveProgress)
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
		&UMA_AutoShootPassiveEffect::FireAtNearestEnemy,
		ActualInterval,
		true,
		FirstDelay
	);
}

FMAPlayerStatSet UMA_AutoShootPassiveEffect::GetCurrentStats() const
{
	if (CachedPlayerState)
	{
		return CachedPlayerState->GetFinalStats();
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 1.f;
	return FallbackStats;
}

float UMA_AutoShootPassiveEffect::ComputeDamage(const FMAPlayerStatSet& Stats) const
{
	return BaseDamage + Stats.Damage * DamageReceiveMultiplier;
}

float UMA_AutoShootPassiveEffect::ComputeEffectiveRange(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseRange + Stats.Range * RangeReceiveMultiplier);
}

float UMA_AutoShootPassiveEffect::ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseProjectileSpeed + Stats.ProjectileSpeed * ProjectileSpeedReceiveMultiplier);
}

float UMA_AutoShootPassiveEffect::ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseScale + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

int32 UMA_AutoShootPassiveEffect::ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0, BasePierce + FMath::RoundToInt(static_cast<float>(Stats.Pierce) * PierceReceiveMultiplier));
}

int32 UMA_AutoShootPassiveEffect::ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(1, BaseProjectileCount + FMath::RoundToInt(static_cast<float>(Stats.ProjectileCount) * ProjectileCountReceiveMultiplier));
}

float UMA_AutoShootPassiveEffect::ComputeEffectiveSpreadAngle(const FMAPlayerStatSet& Stats) const
{
	return BaseSpreadAngle + Stats.SpreadAngle * SpreadAngleReceiveMultiplier;
}

float UMA_AutoShootPassiveEffect::ComputeEffectiveFireInterval(const FMAPlayerStatSet& Stats) const
{
	const float AttackSpeedBonus = Stats.AttackSpeed * AttackSpeedReceiveMultiplier;
	const float IntervalDivisor = FMath::Max(1.f + AttackSpeedBonus, KINDA_SMALL_NUMBER);
	return FMath::Max(BaseFireInterval / IntervalDivisor, MinFireInterval);
}
