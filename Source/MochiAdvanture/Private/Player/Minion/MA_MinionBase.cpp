#include "Player/Minion/MA_MinionBase.h"

#include "AI/MA_AICharacterBase.h"
#include "Components/StaticMeshComponent.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Utility/MA_CollisionChannels.h"

AMA_MinionBase::AMA_MinionBase()
{
	PrimaryActorTick.bCanEverTick = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(MeshComponent);
}

void AMA_MinionBase::InitializeMinion(AMA_CharacterBase* OwnerCharacter)
{
	CachedOwner = OwnerCharacter;
}

// ─────────────────────────────────────────────────────────────
//  Follow
// ─────────────────────────────────────────────────────────────

void AMA_MinionBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!CachedOwner)
	{
		return;
	}

	// 플레이어의 전방·우측 기준 오프셋 위치로 부드럽게 이동
	const FVector OwnerLocation  = CachedOwner->GetActorLocation();
	const FVector ForwardVector  = CachedOwner->GetActorForwardVector();
	const FVector RightVector    = CachedOwner->GetActorRightVector();

	const FVector TargetLocation = OwnerLocation
		+ ForwardVector * FollowOffset.X
		+ RightVector   * FollowOffset.Y
		+ FVector(0.f, 0.f, FollowOffset.Z);

	SetActorLocation(FMath::VInterpTo(GetActorLocation(), TargetLocation, DeltaTime, FollowInterpSpeed));
}

// ─────────────────────────────────────────────────────────────
//  Fire
// ─────────────────────────────────────────────────────────────

void AMA_MinionBase::FireAtNearestEnemy()
{
	if (!CachedOwner || !ProjectileClass)
	{
		return;
	}

	// DetectionRadius 내 AI 탐색
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(CachedOwner);

	TArray<AActor*> OverlapActors;
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		GetActorLocation(),
		DetectionRadius,
		ObjectTypes,
		AMA_AICharacterBase::StaticClass(),
		IgnoredActors,
		OverlapActors
	);

	if (OverlapActors.IsEmpty())
	{
		return;
	}

	// 가장 가까운 생존 AI 선택
	AActor* NearestEnemy = nullptr;
	float MinDistSq = TNumericLimits<float>::Max();

	for (AActor* Actor : OverlapActors)
	{
		if (!Actor || !Actor->Implements<UMA_DamagableInterface>())
		{
			continue;
		}

		if (!IMA_DamagableInterface::Execute_IsAlive(Actor))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(GetActorLocation(), Actor->GetActorLocation());
		if (DistSq < MinDistSq)
		{
			MinDistSq = DistSq;
			NearestEnemy = Actor;
		}
	}

	if (!NearestEnemy)
	{
		return;
	}

	// 수평 방향 계산
	FVector Direction = NearestEnemy->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.f;
	Direction.Normalize();

	// 투사체 스폰
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner     = CachedOwner;
	SpawnParams.Instigator = CachedOwner;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FMAPlayerStatSet OwnerStats = GetCurrentOwnerStats();
	const int32 ProjectileCount = ComputeEffectiveProjectileCount(OwnerStats);
	const float EffectiveSpreadAngle = ComputeEffectiveSpreadAngle(OwnerStats);

	FMAProjectileInitParams Params;
	Params.Damage                = ComputeEffectiveDamage(OwnerStats);
	Params.ProjectileSpeed       = ComputeEffectiveProjectileSpeed(OwnerStats);
	Params.Range                 = ComputeEffectiveRange(OwnerStats);
	Params.Scale                 = ComputeEffectiveScale(OwnerStats);
	Params.Pierce                = ComputeEffectivePierce(OwnerStats);
	Params.CollisionProfileName  = FName("PlayerProjectile");
	if (bCanTriggerProjectileEffects)
	{
		if (UMA_CombatComponent* CombatComponent = CachedOwner->GetMACombatComponent())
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
		AMA_ProjectileBase* Projectile = GetWorld()->SpawnActor<AMA_ProjectileBase>(
			ProjectileClass,
			FTransform(FinalDirection.Rotation(), GetActorLocation()),
			SpawnParams
		);

		if (Projectile)
		{
			Projectile->InitializeProjectile(Params);
		}
	}
}

FMAPlayerStatSet AMA_MinionBase::GetCurrentOwnerStats() const
{
	if (CachedOwner)
	{
		if (const AMA_PlayerStateBase* PlayerState = CachedOwner->GetMAPlayerState())
		{
			return PlayerState->GetFinalStats();
		}
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 0.f;
	return FallbackStats;
}

float AMA_MinionBase::ComputeEffectiveDamage(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseDamage + Stats.Damage * DamageReceiveMultiplier);
}

float AMA_MinionBase::ComputeEffectiveProjectileSpeed(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseProjectileSpeed + Stats.ProjectileSpeed * ProjectileSpeedReceiveMultiplier);
}

float AMA_MinionBase::ComputeEffectiveRange(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseRange + Stats.Range * RangeReceiveMultiplier);
}

float AMA_MinionBase::ComputeEffectiveScale(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseScale + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

int32 AMA_MinionBase::ComputeEffectivePierce(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0, BasePierce + FMath::RoundToInt(static_cast<float>(Stats.Pierce) * PierceReceiveMultiplier));
}

int32 AMA_MinionBase::ComputeEffectiveProjectileCount(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(1, BaseProjectileCount + FMath::RoundToInt(static_cast<float>(Stats.ProjectileCount) * ProjectileCountReceiveMultiplier));
}

float AMA_MinionBase::ComputeEffectiveSpreadAngle(const FMAPlayerStatSet& Stats) const
{
	return BaseSpreadAngle + Stats.SpreadAngle * SpreadAngleReceiveMultiplier;
}

float AMA_MinionBase::ComputeEffectiveFireInterval(float BaseInterval, const FMAPlayerStatSet& Stats) const
{
	const float AttackSpeedBonus = Stats.AttackSpeed * AttackSpeedReceiveMultiplier;
	const float IntervalDivisor = FMath::Max(1.f + AttackSpeedBonus, KINDA_SMALL_NUMBER);
	return BaseInterval / IntervalDivisor;
}
