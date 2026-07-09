#include "Player/Passive/Effects/MA_PeriodicNearbyDamageEffect.h"

#include "Components/DecalComponent.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "TimerManager.h"
#include "Utility/MA_EffectFunctionLibrary.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_DamageTargetPolicy.h"

static constexpr float MinPeriodicNearbyDamageInterval = 0.05f;
static constexpr float DecalFadeTickInterval = 1.f / 60.f;

void UMA_PeriodicNearbyDamageEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	OwnerCharacter = Character;
	if (!Character) return;

	CachedPlayerState = Character->GetMAPlayerState();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState->OnFinalStatsChanged.AddUObject(this, &UMA_PeriodicNearbyDamageEffect::HandleFinalStatsChanged);
	}

	bIsCharged = false;
	RefreshChargeTimer(false);
}

void UMA_PeriodicNearbyDamageEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ChargeTimerHandle);
		World->GetTimerManager().ClearTimer(TargetSearchTimerHandle);
	}
	ChargeIntervalTimerState.Reset();
	if (CachedPlayerState)
	{
		CachedPlayerState->OnFinalStatsChanged.RemoveAll(this);
		CachedPlayerState = nullptr;
	}
	bIsCharged = false;
	OwnerCharacter = nullptr;
}

void UMA_PeriodicNearbyDamageEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_PeriodicNearbyDamageEffect* Other = Cast<UMA_PeriodicNearbyDamageEffect>(Stack);
	if (!Other) return;

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseRadius += Other->BaseRadius;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	BaseDamageInterval += Other->BaseDamageInterval;
	AttackSpeedReceiveMultiplier += Other->AttackSpeedReceiveMultiplier;
	TargetSearchInterval = Other->TargetSearchInterval > 0.f ? Other->TargetSearchInterval : TargetSearchInterval;
	DamageVFXScale += Other->DamageVFXScale;
	CameraShakeScale += Other->CameraShakeScale;
	DecalProjectionDepth = FMath::Max(DecalProjectionDepth, Other->DecalProjectionDepth);
	DecalInitialOpacity = FMath::Max(DecalInitialOpacity, Other->DecalInitialOpacity);
	DecalFadeDuration = FMath::Max(DecalFadeDuration, Other->DecalFadeDuration);
	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}
	if (Other->DamageVFX)
	{
		DamageVFX = Other->DamageVFX;
	}
	if (Other->CameraShakeClass)
	{
		CameraShakeClass = Other->CameraShakeClass;
	}
	if (Other->DamageDecalMaterial)
	{
		DamageDecalMaterial = Other->DamageDecalMaterial;
	}
	if (!Other->DecalOpacityParameterName.IsNone())
	{
		DecalOpacityParameterName = Other->DecalOpacityParameterName;
	}
	DecalZOffset = Other->DecalZOffset;

	RefreshChargeTimer(true);
}

void UMA_PeriodicNearbyDamageEffect::CompleteCharge()
{
	ChargeIntervalTimerState.Reset();
	bIsCharged = true;
	TryTriggerChargedDamage();

	if (bIsCharged)
	{
		StartTargetSearchTimer();
	}
}

void UMA_PeriodicNearbyDamageEffect::TryTriggerChargedDamage()
{
	if (!OwnerCharacter || !bIsCharged) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	const FVector Origin = OwnerCharacter->GetActorLocation();
	const FMAPlayerStatSet Stats = GetCurrentStats();
	const float EffectiveRadius = ComputeEffectiveRadius(Stats);
	if (EffectiveRadius <= 0.f) return;

	TArray<AActor*> Targets = FindValidTargets(Origin, EffectiveRadius);
	if (Targets.IsEmpty())
	{
		return;
	}

	ApplyChargedDamage(Targets, Origin, Stats, EffectiveRadius);
	bIsCharged = false;
	StopTargetSearchTimer();
	RefreshChargeTimer(false);
}

void UMA_PeriodicNearbyDamageEffect::ApplyChargedDamage(const TArray<AActor*>& Targets, FVector Origin, const FMAPlayerStatSet& Stats, float EffectiveRadius)
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	if (DamageVFX)
	{
		const FVector EffectiveVFXScale = ComputeEffectiveVFXScale(EffectiveRadius);
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			World,
			DamageVFX,
			Origin,
			FRotator::ZeroRotator,
			EffectiveVFXScale
		);
	}

	SpawnDamageDecal(Origin, EffectiveRadius);

	if (CameraShakeClass && CameraShakeScale > 0.f)
	{
		UMA_EffectFunctionLibrary::ShakeCamera(World, CameraShakeClass, CameraShakeScale);
	}

	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	const float BaseDamageToApply = ComputeDamage(Stats);
	const float DamageToApply = CachedPlayerState
		? CachedPlayerState->ApplyDamageTypeScale(BaseDamageToApply, DamageTypeClass)
		: BaseDamageToApply;

	for (AActor* Target : Targets)
	{
		const FVector ShotDirection = (Target->GetActorLocation() - Origin).GetSafeNormal();
		FHitResult HitResult;
		HitResult.ImpactPoint = Target->GetActorLocation();

		UGameplayStatics::ApplyPointDamage(
			Target,
			DamageToApply,
			ShotDirection,
			HitResult,
			OwnerCharacter->GetController(),
			OwnerCharacter,
			EffectiveDamageType
		);
	}
}

TArray<AActor*> UMA_PeriodicNearbyDamageEffect::FindValidTargets(FVector Origin, float EffectiveRadius) const
{
	TArray<AActor*> ValidTargets;
	if (!OwnerCharacter || EffectiveRadius <= 0.f)
	{
		return ValidTargets;
	}

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World)
	{
		return ValidTargets;
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(OwnerCharacter);

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

	TArray<AActor*> OverlapActors;
	UKismetSystemLibrary::SphereOverlapActors(
		World,
		Origin,
		EffectiveRadius,
		ObjectTypes,
		nullptr,
		IgnoredActors,
		OverlapActors
	);

	for (AActor* Target : OverlapActors)
	{
		if (!MADamageTargetPolicy::CanDamageTarget(Target, EMADamageTargetPolicy::PlayerProjectileTargets))
		{
			continue;
		}

		if (!Target->Implements<UMA_DamagableInterface>() || !IMA_DamagableInterface::Execute_IsAlive(Target))
		{
			continue;
		}

		ValidTargets.Add(Target);
	}

	return ValidTargets;
}

void UMA_PeriodicNearbyDamageEffect::RefreshChargeTimer(bool bPreserveProgress)
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	FTimerManager& TimerManager = World->GetTimerManager();

	if (bIsCharged)
	{
		TimerManager.ClearTimer(ChargeTimerHandle);
		ChargeIntervalTimerState.Reset();
		TryTriggerChargedDamage();
		if (bIsCharged)
		{
			StartTargetSearchTimer();
		}
		return;
	}

	StopTargetSearchTimer();
	const float ActualInterval = ComputeEffectiveDamageInterval(GetCurrentStats());

	if (bPreserveProgress
		&& ChargeIntervalTimerState.HasActiveCycle()
		&& !ChargeIntervalTimerState.IsIntervalDifferent(ActualInterval)
		&& TimerManager.IsTimerActive(ChargeTimerHandle))
	{
		return;
	}

	const float FirstDelay = ChargeIntervalTimerState.GetFirstDelay(World, ActualInterval, bPreserveProgress);
	ChargeIntervalTimerState.ScheduleCycle(World, ActualInterval, bPreserveProgress);
	TimerManager.SetTimer(
		ChargeTimerHandle,
		this,
		&UMA_PeriodicNearbyDamageEffect::CompleteCharge,
		ActualInterval,
		false,
		FirstDelay
	);
}

void UMA_PeriodicNearbyDamageEffect::StartTargetSearchTimer()
{
	if (!OwnerCharacter || !bIsCharged) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	World->GetTimerManager().ClearTimer(TargetSearchTimerHandle);
	World->GetTimerManager().SetTimer(
		TargetSearchTimerHandle,
		this,
		&UMA_PeriodicNearbyDamageEffect::TryTriggerChargedDamage,
		FMath::Max(TargetSearchInterval, KINDA_SMALL_NUMBER),
		true
	);
}

void UMA_PeriodicNearbyDamageEffect::StopTargetSearchTimer()
{
	if (!OwnerCharacter) return;

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	World->GetTimerManager().ClearTimer(TargetSearchTimerHandle);
}

void UMA_PeriodicNearbyDamageEffect::HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats)
{
	(void)InFinalStats;
	RefreshChargeTimer(true);
}

FMAPlayerStatSet UMA_PeriodicNearbyDamageEffect::GetCurrentStats() const
{
	if (CachedPlayerState)
	{
		return CachedPlayerState->GetFinalStats();
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 1.f;
	return FallbackStats;
}

float UMA_PeriodicNearbyDamageEffect::ComputeDamage(const FMAPlayerStatSet& Stats) const
{
	return BaseDamage + Stats.Damage * DamageReceiveMultiplier;
}

float UMA_PeriodicNearbyDamageEffect::ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseRadius + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

float UMA_PeriodicNearbyDamageEffect::ComputeEffectiveDamageInterval(const FMAPlayerStatSet& Stats) const
{
	const float AttackSpeedBonus = Stats.AttackSpeed * AttackSpeedReceiveMultiplier;
	const float IntervalDivisor = FMath::Max(1.f + AttackSpeedBonus, KINDA_SMALL_NUMBER);
	return FMath::Max(BaseDamageInterval / IntervalDivisor, MinPeriodicNearbyDamageInterval);
}

FVector UMA_PeriodicNearbyDamageEffect::ComputeEffectiveVFXScale(float EffectiveRadius) const
{
	if (BaseRadius <= KINDA_SMALL_NUMBER)
	{
		return DamageVFXScale;
	}

	return DamageVFXScale * FMath::Max(0.f, EffectiveRadius / BaseRadius);
}

void UMA_PeriodicNearbyDamageEffect::SpawnDamageDecal(FVector Location, float EffectiveRadius) const
{
	if (!OwnerCharacter || !DamageDecalMaterial || EffectiveRadius <= 0.f)
	{
		return;
	}

	UWorld* World = OwnerCharacter->GetWorld();
	if (!World)
	{
		return;
	}

	const FVector DecalLocation = Location + FVector(0.f, 0.f, DecalZOffset);
	const FVector DecalSize(FMath::Max(DecalProjectionDepth, 1.f), EffectiveRadius, EffectiveRadius);
	UDecalComponent* DecalComp = UGameplayStatics::SpawnDecalAtLocation(
		World,
		DamageDecalMaterial,
		DecalSize,
		DecalLocation,
		FRotator(-90.f, 0.f, 0.f),
		DecalFadeDuration + DecalFadeTickInterval
	);

	if (!DecalComp)
	{
		return;
	}

	UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(DamageDecalMaterial, DecalComp);
	if (!DynamicMaterial)
	{
		return;
	}

	DynamicMaterial->SetScalarParameterValue(DecalOpacityParameterName, FMath::Max(0.f, DecalInitialOpacity));
	DecalComp->SetDecalMaterial(DynamicMaterial);
	StartDamageDecalFade(DecalComp, DynamicMaterial);
}

void UMA_PeriodicNearbyDamageEffect::StartDamageDecalFade(UDecalComponent* DecalComp, UMaterialInstanceDynamic* DynamicMaterial) const
{
	if (!DecalComp || !DynamicMaterial)
	{
		return;
	}

	UWorld* World = DecalComp->GetWorld();
	if (!World)
	{
		DecalComp->DestroyComponent();
		return;
	}

	const float FadeDuration = FMath::Max(DecalFadeDuration, 0.f);
	const float InitialOpacity = FMath::Max(0.f, DecalInitialOpacity);
	const FName OpacityParameterName = DecalOpacityParameterName;

	if (FadeDuration <= KINDA_SMALL_NUMBER)
	{
		DynamicMaterial->SetScalarParameterValue(OpacityParameterName, 0.f);
		DecalComp->DestroyComponent();
		return;
	}

	TWeakObjectPtr<UDecalComponent> WeakDecal(DecalComp);
	TWeakObjectPtr<UMaterialInstanceDynamic> WeakMaterial(DynamicMaterial);
	TWeakObjectPtr<UWorld> WeakWorld(World);
	TSharedRef<float> ElapsedTime = MakeShared<float>(0.f);
	TSharedRef<FTimerHandle> FadeTimerHandle = MakeShared<FTimerHandle>();

	World->GetTimerManager().SetTimer(
		*FadeTimerHandle,
		FTimerDelegate::CreateLambda([WeakDecal, WeakMaterial, WeakWorld, ElapsedTime, FadeTimerHandle, FadeDuration, InitialOpacity, OpacityParameterName]()
		{
			UDecalComponent* Decal = WeakDecal.Get();
			UMaterialInstanceDynamic* Material = WeakMaterial.Get();
			if (!Decal || !Material)
			{
				if (UWorld* TimerWorld = WeakWorld.Get())
				{
					TimerWorld->GetTimerManager().ClearTimer(*FadeTimerHandle);
				}
				return;
			}

			UWorld* DecalWorld = Decal->GetWorld();
			if (!DecalWorld)
			{
				if (UWorld* TimerWorld = WeakWorld.Get())
				{
					TimerWorld->GetTimerManager().ClearTimer(*FadeTimerHandle);
				}
				Decal->DestroyComponent();
				return;
			}

			*ElapsedTime += DecalFadeTickInterval;
			const float Alpha = FMath::Clamp(*ElapsedTime / FadeDuration, 0.f, 1.f);
			Material->SetScalarParameterValue(OpacityParameterName, FMath::Lerp(InitialOpacity, 0.f, Alpha));

			if (Alpha >= 1.f)
			{
				DecalWorld->GetTimerManager().ClearTimer(*FadeTimerHandle);
				Decal->DestroyComponent();
			}
		}),
		DecalFadeTickInterval,
		true
	);
}
