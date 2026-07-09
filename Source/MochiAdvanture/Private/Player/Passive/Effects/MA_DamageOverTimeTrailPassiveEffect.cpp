#include "Player/Passive/Effects/MA_DamageOverTimeTrailPassiveEffect.h"

#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraComponent.h"
#include "Player/MA_CharacterBase.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"

static constexpr float MinDamageOverTimeTrailSpawnInterval = 0.05f;
static constexpr float MinDamageOverTimeTrailDamageInterval = 0.05f;

void UMA_DamageOverTimeTrailPassiveEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	OwnerCharacter = Character;
	if (!Character) return;

	CachedPlayerState = Character->GetMAPlayerState();

	RefreshSpawnTimer(false);
	RefreshDamageTickTimer();
}

void UMA_DamageOverTimeTrailPassiveEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
		World->GetTimerManager().ClearTimer(DamageTickTimerHandle);
	}
	SpawnIntervalTimerState.Reset();

	for (FMADamageOverTimeTrailArea& Area : ActiveAreas)
	{
		ReleaseAreaVFX(Area);
	}
	ActiveAreas.Empty();

	CachedPlayerState = nullptr;
	OwnerCharacter = nullptr;
}

void UMA_DamageOverTimeTrailPassiveEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DamageOverTimeTrailPassiveEffect* Other = Cast<UMA_DamageOverTimeTrailPassiveEffect>(Stack);
	if (!Other) return;

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	DamageInterval += Other->DamageInterval;
	BaseRadius += Other->BaseRadius;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	Duration += Other->Duration;
	SpawnInterval += Other->SpawnInterval;
	GroundZOffset = Other->GroundZOffset;
	GroundTraceUpDistance = FMath::Max(GroundTraceUpDistance, Other->GroundTraceUpDistance);
	GroundTraceDownDistance = FMath::Max(GroundTraceDownDistance, Other->GroundTraceDownDistance);
	bProjectToGround = Other->bProjectToGround;
	TargetPolicy = Other->TargetPolicy;
	MaxActiveAreas = FMath::Max(MaxActiveAreas, Other->MaxActiveAreas);
	TrailVFXScale += Other->TrailVFXScale;
	bScaleVFXWithRadius = Other->bScaleVFXWithRadius;
	bDrawDebugAreas = Other->bDrawDebugAreas;
	DebugAreaColor = Other->DebugAreaColor;
	DebugLineThickness = Other->DebugLineThickness;

	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}
	if (Other->TrailVFX)
	{
		TrailVFX = Other->TrailVFX;
	}

	RefreshSpawnTimer(true);
	RefreshDamageTickTimer();
}

void UMA_DamageOverTimeTrailPassiveEffect::AddTrailArea()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	const FMAPlayerStatSet Stats = GetCurrentStats();
	const float ActualSpawnInterval = ComputeEffectiveSpawnInterval();
	SpawnIntervalTimerState.MarkCycleTriggered(World, ActualSpawnInterval);

	RemoveExpiredAreas();

	const float EffectiveRadius = ComputeEffectiveRadius(Stats);
	if (EffectiveRadius <= 0.f || Duration <= 0.f)
	{
		return;
	}

	FMADamageOverTimeTrailArea& NewArea = ActiveAreas.AddDefaulted_GetRef();
	NewArea.Location = ResolveSpawnLocation();
	NewArea.Radius = EffectiveRadius;
	NewArea.Damage = ComputeDamage(Stats);
	NewArea.ExpireTimeSeconds = World->GetTimeSeconds() + Duration;

	if (TrailVFX)
	{
		NewArea.VFXComponent = UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			World,
			TrailVFX,
			NewArea.Location,
			FRotator::ZeroRotator,
			ComputeEffectiveVFXScale(EffectiveRadius)
		);
	}

	TrimActiveAreasToLimit();
}

void UMA_DamageOverTimeTrailPassiveEffect::ApplyDamageTick()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	RemoveExpiredAreas();
	if (ActiveAreas.IsEmpty())
	{
		return;
	}

	DrawDebugAreas();

	if (!CachedPlayerState)
	{
		CachedPlayerState = OwnerCharacter->GetMAPlayerState();
	}

	TMap<TWeakObjectPtr<AActor>, float> BestDamageByTarget;
	const TArray<AActor*> CandidateTargets = FindCandidateTargets();

	for (AActor* Target : CandidateTargets)
	{
		if (!IsValidDamageTarget(Target))
		{
			continue;
		}

		for (const FMADamageOverTimeTrailArea& Area : ActiveAreas)
		{
			if (!IsTargetInsideArea(Target, Area))
			{
				continue;
			}

			TWeakObjectPtr<AActor> TargetKey(Target);
			float* ExistingDamage = BestDamageByTarget.Find(TargetKey);
			if (!ExistingDamage || Area.Damage > *ExistingDamage)
			{
				BestDamageByTarget.Add(TargetKey, Area.Damage);
			}
		}
	}

	if (BestDamageByTarget.IsEmpty())
	{
		return;
	}

	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());

	for (const TPair<TWeakObjectPtr<AActor>, float>& Entry : BestDamageByTarget)
	{
		AActor* Target = Entry.Key.Get();
		if (!Target)
		{
			continue;
		}

		float DamageToApply = Entry.Value;
		if (CachedPlayerState)
		{
			DamageToApply = CachedPlayerState->ApplyDamageTypeScale(DamageToApply, DamageTypeClass);
		}

		UGameplayStatics::ApplyDamage(
			Target,
			DamageToApply,
			OwnerCharacter->GetController(),
			OwnerCharacter,
			EffectiveDamageType
		);
	}
}

void UMA_DamageOverTimeTrailPassiveEffect::RefreshSpawnTimer(bool bPreserveProgress)
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	FTimerManager& TimerManager = World->GetTimerManager();
	const float ActualInterval = ComputeEffectiveSpawnInterval();

	if (bPreserveProgress
		&& SpawnIntervalTimerState.HasActiveCycle()
		&& !SpawnIntervalTimerState.IsIntervalDifferent(ActualInterval)
		&& TimerManager.IsTimerActive(SpawnTimerHandle))
	{
		return;
	}

	const float FirstDelay = SpawnIntervalTimerState.GetFirstDelay(World, ActualInterval, bPreserveProgress);
	SpawnIntervalTimerState.ScheduleCycle(World, ActualInterval, bPreserveProgress);
	TimerManager.SetTimer(
		SpawnTimerHandle,
		this,
		&UMA_DamageOverTimeTrailPassiveEffect::AddTrailArea,
		ActualInterval,
		true,
		FirstDelay
	);
}

void UMA_DamageOverTimeTrailPassiveEffect::RefreshDamageTickTimer()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	World->GetTimerManager().SetTimer(
		DamageTickTimerHandle,
		this,
		&UMA_DamageOverTimeTrailPassiveEffect::ApplyDamageTick,
		FMath::Max(DamageInterval, MinDamageOverTimeTrailDamageInterval),
		true
	);
}

FVector UMA_DamageOverTimeTrailPassiveEffect::ResolveSpawnLocation() const
{
	if (!OwnerCharacter)
	{
		return FVector::ZeroVector;
	}

	const FVector Origin = OwnerCharacter->GetActorLocation();
	if (!bProjectToGround)
	{
		return Origin + FVector(0.f, 0.f, GroundZOffset);
	}

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World)
	{
		return Origin + FVector(0.f, 0.f, GroundZOffset);
	}

	const FVector TraceStart = Origin + FVector(0.f, 0.f, FMath::Max(0.f, GroundTraceUpDistance));
	const FVector TraceEnd = Origin - FVector(0.f, 0.f, FMath::Max(0.f, GroundTraceDownDistance));
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(DamageOverTimeTrailGroundTrace), false, OwnerCharacter);

	FHitResult HitResult;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return HitResult.ImpactPoint + FVector(0.f, 0.f, GroundZOffset);
	}

	return Origin + FVector(0.f, 0.f, GroundZOffset);
}

void UMA_DamageOverTimeTrailPassiveEffect::RemoveExpiredAreas()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	const float Now = World->GetTimeSeconds();
	for (int32 Index = ActiveAreas.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveAreas[Index].ExpireTimeSeconds > Now)
		{
			continue;
		}

		ReleaseAreaVFX(ActiveAreas[Index]);
		ActiveAreas.RemoveAtSwap(Index);
	}
}

void UMA_DamageOverTimeTrailPassiveEffect::TrimActiveAreasToLimit()
{
	const int32 SafeMaxActiveAreas = FMath::Max(1, MaxActiveAreas);
	while (ActiveAreas.Num() > SafeMaxActiveAreas)
	{
		int32 OldestIndex = 0;
		for (int32 Index = 1; Index < ActiveAreas.Num(); ++Index)
		{
			if (ActiveAreas[Index].ExpireTimeSeconds < ActiveAreas[OldestIndex].ExpireTimeSeconds)
			{
				OldestIndex = Index;
			}
		}

		ReleaseAreaVFX(ActiveAreas[OldestIndex]);
		ActiveAreas.RemoveAtSwap(OldestIndex);
	}
}

void UMA_DamageOverTimeTrailPassiveEffect::ReleaseAreaVFX(FMADamageOverTimeTrailArea& Area) const
{
	TObjectPtr<UNiagaraComponent> VFXComponent = Area.VFXComponent;
	Area.VFXComponent = nullptr;

	if (VFXComponent)
	{
		DeactivateAndDestroyNiagaraComponent(VFXComponent);
	}
}

void UMA_DamageOverTimeTrailPassiveEffect::DrawDebugAreas() const
{
	if (!bDrawDebugAreas || !OwnerCharacter)
	{
		return;
	}

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World)
	{
		return;
	}

	const float LifeTime = FMath::Max(DamageInterval, MinDamageOverTimeTrailDamageInterval);
	const float Thickness = FMath::Max(DebugLineThickness, 0.f);
	for (const FMADamageOverTimeTrailArea& Area : ActiveAreas)
	{
		DrawDebugSphere(
			World,
			Area.Location,
			Area.Radius,
			32,
			DebugAreaColor,
			false,
			LifeTime,
			0,
			Thickness
		);
	}
}

TArray<AActor*> UMA_DamageOverTimeTrailPassiveEffect::FindCandidateTargets() const
{
	TArray<AActor*> Targets;
	if (!OwnerCharacter || ActiveAreas.IsEmpty())
	{
		return Targets;
	}

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World)
	{
		return Targets;
	}

	FBox Bounds(ForceInit);
	for (const FMADamageOverTimeTrailArea& Area : ActiveAreas)
	{
		const float Radius = FMath::Max(Area.Radius, 0.f);
		Bounds += Area.Location - FVector(Radius);
		Bounds += Area.Location + FVector(Radius);
	}

	if (!Bounds.IsValid)
	{
		return Targets;
	}

	const FVector QueryOrigin = Bounds.GetCenter();
	const float QueryRadius = Bounds.GetExtent().Size();
	if (QueryRadius <= 0.f)
	{
		return Targets;
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(OwnerCharacter);

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

	UKismetSystemLibrary::SphereOverlapActors(
		World,
		QueryOrigin,
		QueryRadius,
		ObjectTypes,
		nullptr,
		IgnoredActors,
		Targets
	);

	return Targets;
}

bool UMA_DamageOverTimeTrailPassiveEffect::IsValidDamageTarget(AActor* Target) const
{
	return Target
		&& Target != OwnerCharacter
		&& MADamageTargetPolicy::CanDamageTarget(Target, TargetPolicy)
		&& Target->Implements<UMA_DamagableInterface>()
		&& IMA_DamagableInterface::Execute_IsAlive(Target);
}

bool UMA_DamageOverTimeTrailPassiveEffect::IsTargetInsideArea(AActor* Target, const FMADamageOverTimeTrailArea& Area) const
{
	if (!Target || Area.Radius <= 0.f)
	{
		return false;
	}

	const float EffectiveRadius = Area.Radius + GetTargetCollisionRadius(Target);
	return FVector::DistSquared2D(Target->GetActorLocation(), Area.Location) <= FMath::Square(EffectiveRadius);
}

float UMA_DamageOverTimeTrailPassiveEffect::GetTargetCollisionRadius(AActor* Target) const
{
	if (!Target)
	{
		return 0.f;
	}

	if (const UCapsuleComponent* Capsule = Target->FindComponentByClass<UCapsuleComponent>())
	{
		return FMath::Max(Capsule->GetScaledCapsuleRadius(), 0.f);
	}

	if (const UPrimitiveComponent* RootPrimitive = Cast<UPrimitiveComponent>(Target->GetRootComponent()))
	{
		const FVector Extent = RootPrimitive->Bounds.BoxExtent;
		return FMath::Max(Extent.X, Extent.Y);
	}

	const FBox Bounds = Target->GetComponentsBoundingBox(true);
	if (Bounds.IsValid)
	{
		const FVector Extent = Bounds.GetExtent();
		return FMath::Max(Extent.X, Extent.Y);
	}

	return 0.f;
}

FMAPlayerStatSet UMA_DamageOverTimeTrailPassiveEffect::GetCurrentStats() const
{
	if (CachedPlayerState)
	{
		return CachedPlayerState->GetFinalStats();
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 1.f;
	return FallbackStats;
}

float UMA_DamageOverTimeTrailPassiveEffect::ComputeDamage(const FMAPlayerStatSet& Stats) const
{
	return BaseDamage + Stats.Damage * DamageReceiveMultiplier;
}

float UMA_DamageOverTimeTrailPassiveEffect::ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseRadius + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

float UMA_DamageOverTimeTrailPassiveEffect::ComputeEffectiveSpawnInterval() const
{
	return FMath::Max(SpawnInterval, MinDamageOverTimeTrailSpawnInterval);
}

FVector UMA_DamageOverTimeTrailPassiveEffect::ComputeEffectiveVFXScale(float EffectiveRadius) const
{
	if (!bScaleVFXWithRadius || BaseRadius <= KINDA_SMALL_NUMBER)
	{
		return TrailVFXScale;
	}

	return TrailVFXScale * FMath::Max(EffectiveRadius / BaseRadius, 0.f);
}
