#include "Player/Passive/Effects/MA_HitNearbyDamageEffect.h"

#include "Components/DecalComponent.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/Effects/MA_EffectCascade.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_DamageTargetPolicy.h"

static constexpr float HitNearbyDamageDecalFadeTickInterval = 1.f / 60.f;

void UMA_HitNearbyDamageEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	CachedPlayerState = Character->GetMAPlayerState();
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_HitNearbyDamageEffect::OnCharacterTakeDamage);
}

void UMA_HitNearbyDamageEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_HitNearbyDamageEffect::OnCharacterTakeDamage);
	}

	CachedPlayerState = nullptr;
	CachedCharacter = nullptr;
}

void UMA_HitNearbyDamageEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_HitNearbyDamageEffect* Other = Cast<UMA_HitNearbyDamageEffect>(Stack);
	if (!Other) return;

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseRadius += Other->BaseRadius;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;
	DamageVFXScale += Other->DamageVFXScale;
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
	if (Other->DamageDecalMaterial)
	{
		DamageDecalMaterial = Other->DamageDecalMaterial;
	}
	if (!Other->DecalOpacityParameterName.IsNone())
	{
		DecalOpacityParameterName = Other->DecalOpacityParameterName;
	}
	DecalZOffset = Other->DecalZOffset;
}

void UMA_HitNearbyDamageEffect::OnCharacterTakeDamage(AActor* DamagedActor, float Damage,
                                                      const UDamageType* DamageType,
                                                      AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || !CachedCharacter || DamagedActor != CachedCharacter)
	{
		return;
	}

	ApplyNearbyDamage(CachedCharacter->GetActorLocation());
}

void UMA_HitNearbyDamageEffect::ApplyNearbyDamage(FVector Origin)
{
	if (!CachedCharacter) return;

	UWorld* World = CachedCharacter->GetWorld();
	if (!World) return;

	if (!CachedPlayerState)
	{
		CachedPlayerState = CachedCharacter->GetMAPlayerState();
	}

	const FMAPlayerStatSet Stats = GetCurrentStats();
	const float EffectiveRadius = ComputeEffectiveRadius(Stats);
	if (EffectiveRadius <= 0.f)
	{
		return;
	}

	const TArray<AActor*> Targets = FindValidTargets(Origin, EffectiveRadius);
	if (Targets.IsEmpty())
	{
		return;
	}

	if (DamageVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			World,
			DamageVFX,
			Origin,
			FRotator::ZeroRotator,
			DamageVFXScale
		);
	}

	SpawnDamageDecal(Origin, EffectiveRadius);

	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	const float BaseDamageToApply = ComputeDamage(Stats);
	const float DamageToApply = CachedPlayerState
		? CachedPlayerState->ApplyDamageTypeScale(BaseDamageToApply, DamageTypeClass)
		: BaseDamageToApply;

	UMA_CombatComponent* CombatComponent = CachedCharacter->GetMACombatComponent();
	const TArray<TObjectPtr<UMA_ProjectileEffect>>* ActiveEffects = CombatComponent
		? &CombatComponent->GetActiveProjectileEffects()
		: nullptr;
	const bool bCanDispatchCascade = bCanTriggerProjectileEffects && ActiveEffects && !ActiveEffects->IsEmpty();

	FMAEffectCascadeSource Source;
	Source.World = World;
	Source.Owner = CachedCharacter;
	Source.Instigator = CachedCharacter;
	Source.Controller = CachedCharacter->GetController();
	Source.DamageCauser = CachedCharacter;
	Source.SourceActor = CachedCharacter;
	Source.Effects = ActiveEffects;
	Source.CollisionProfileName = FName(TEXT("PlayerProjectile"));
	Source.SourceForward = CachedCharacter->GetActorForwardVector();

	for (AActor* Target : Targets)
	{
		const FVector ShotDirection = (Target->GetActorLocation() - Origin).GetSafeNormal();
		FHitResult HitResult;
		HitResult.ImpactPoint = Target->GetActorLocation();

		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
			Target,
			DamageToApply,
			ShotDirection,
			HitResult,
			CachedCharacter->GetController(),
			CachedCharacter,
			EffectiveDamageType
		);

		if (AppliedDamage > 0.f && bCanDispatchCascade)
		{
			FMAProjectileEventInfo Info;
			Info.Damage = AppliedDamage;
			Info.Pierce = 0;
			Info.Range = Stats.Range;
			Info.Scale = Stats.ProjectileScale;
			Info.ProjectileSpeed = Stats.ProjectileSpeed;

			Source.SourceForward = ShotDirection.IsNearlyZero() ? CachedCharacter->GetActorForwardVector() : ShotDirection;
			MAEffectCascade::DispatchHitEffects(*ActiveEffects, Target, Target->GetActorLocation(), Info, FMAEffectCascadeContext(), Source);
		}
	}
}

TArray<AActor*> UMA_HitNearbyDamageEffect::FindValidTargets(FVector Origin, float EffectiveRadius) const
{
	TArray<AActor*> ValidTargets;
	if (!CachedCharacter || EffectiveRadius <= 0.f)
	{
		return ValidTargets;
	}

	UWorld* World = CachedCharacter->GetWorld();
	if (!World)
	{
		return ValidTargets;
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(CachedCharacter);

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

FMAPlayerStatSet UMA_HitNearbyDamageEffect::GetCurrentStats() const
{
	if (CachedPlayerState)
	{
		return CachedPlayerState->GetFinalStats();
	}

	FMAPlayerStatSet FallbackStats;
	FallbackStats.Damage = 1.f;
	return FallbackStats;
}

float UMA_HitNearbyDamageEffect::ComputeDamage(const FMAPlayerStatSet& Stats) const
{
	return BaseDamage + Stats.Damage * DamageReceiveMultiplier;
}

float UMA_HitNearbyDamageEffect::ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const
{
	return FMath::Max(0.f, BaseRadius + Stats.ProjectileScale * ProjectileScaleReceiveMultiplier);
}

void UMA_HitNearbyDamageEffect::SpawnDamageDecal(FVector Location, float EffectiveRadius) const
{
	if (!CachedCharacter || !DamageDecalMaterial || EffectiveRadius <= 0.f)
	{
		return;
	}

	UWorld* World = CachedCharacter->GetWorld();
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
		DecalFadeDuration + HitNearbyDamageDecalFadeTickInterval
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

void UMA_HitNearbyDamageEffect::StartDamageDecalFade(UDecalComponent* DecalComp, UMaterialInstanceDynamic* DynamicMaterial) const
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

			*ElapsedTime += HitNearbyDamageDecalFadeTickInterval;
			const float Alpha = FMath::Clamp(*ElapsedTime / FadeDuration, 0.f, 1.f);
			Material->SetScalarParameterValue(OpacityParameterName, FMath::Lerp(InitialOpacity, 0.f, Alpha));

			if (Alpha >= 1.f)
			{
				DecalWorld->GetTimerManager().ClearTimer(*FadeTimerHandle);
				Decal->DestroyComponent();
			}
		}),
		HitNearbyDamageDecalFadeTickInterval,
		true
	);
}
