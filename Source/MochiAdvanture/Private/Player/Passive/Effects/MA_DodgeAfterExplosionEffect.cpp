#include "Player/Passive/Effects/MA_DodgeAfterExplosionEffect.h"

#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_DamageTargetPolicy.h"

namespace
{
	const FName DodgeAfterExplosionScaleParameterName(TEXT("Scale"));
	const FName DodgeAfterExplosionSizeParameterName(TEXT("_Size"));

	bool MADodgeAfterExplosionHasFloatParameter(UNiagaraSystem* System, const TCHAR* ParameterName)
	{
		if (!System)
		{
			return false;
		}

		TArray<FNiagaraVariable> ExposedParams;
		System->GetExposedParameters().GetParameters(ExposedParams);
		return ExposedParams.ContainsByPredicate([ParameterName](const FNiagaraVariable& Var)
		{
			const FString Name = Var.GetName().ToString();
			return Name == FString::Printf(TEXT("User.%s"), ParameterName) || Name == ParameterName;
		});
	}

	FName MAResolveDodgeAfterExplosionScaleParameterName(UNiagaraSystem* System)
	{
		if (MADodgeAfterExplosionHasFloatParameter(System, TEXT("Scale")))
		{
			return DodgeAfterExplosionScaleParameterName;
		}

		if (MADodgeAfterExplosionHasFloatParameter(System, TEXT("_Size")))
		{
			return DodgeAfterExplosionSizeParameterName;
		}

		return NAME_None;
	}

	float MAGetDodgeAfterExplosionScaleScalar(const FVector& Scale)
	{
		return FMath::Max(Scale.X, FMath::Max(Scale.Y, Scale.Z));
	}
}

void UMA_DodgeAfterExplosionEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnDodgeStarted.AddDynamic(this, &UMA_DodgeAfterExplosionEffect::OnDodgeStarted);
}

void UMA_DodgeAfterExplosionEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnDodgeStarted.RemoveDynamic(this, &UMA_DodgeAfterExplosionEffect::OnDodgeStarted);
	}

	if (CachedCharacter && CachedCharacter->GetWorld())
	{
		for (TPair<int32, FTimerHandle>& Pair : PendingTimers)
		{
			CachedCharacter->GetWorld()->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	PendingTimers.Empty();

	for (TPair<int32, TObjectPtr<UNiagaraComponent>>& Pair : PendingPreExplosionVFX)
	{
		if (Pair.Value)
		{
			Pair.Value->ReleaseToPool();
			Pair.Value = nullptr;
		}
	}
	PendingPreExplosionVFX.Empty();

	CachedCharacter = nullptr;
}

void UMA_DodgeAfterExplosionEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DodgeAfterExplosionEffect* Other = Cast<UMA_DodgeAfterExplosionEffect>(Stack);
	if (!Other) return;

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BaseRadius += Other->BaseRadius;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	PreExplosionVFXScale += Other->PreExplosionVFXScale;
	ExplosionVFXScale += Other->ExplosionVFXScale;
	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;

	if (Other->Delay > 0.f)
	{
		Delay = Other->Delay;
	}
	if (Other->ExplosionVFX)
	{
		ExplosionVFX = Other->ExplosionVFX;
	}
	if (Other->PreExplosionVFX)
	{
		PreExplosionVFX = Other->PreExplosionVFX;
	}
	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}
}

void UMA_DodgeAfterExplosionEffect::OnDodgeStarted()
{
	if (!CachedCharacter || !CachedCharacter->GetWorld()) return;

	const int32 ExplosionId = NextExplosionId++;
	const FVector Location = CachedCharacter->GetActorLocation();

	if (UNiagaraComponent* VFXComp = SpawnPreExplosionVFX(Location))
	{
		PendingPreExplosionVFX.Add(ExplosionId, VFXComp);
	}

	if (Delay <= 0.f)
	{
		Explode(ExplosionId, Location);
		return;
	}

	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &UMA_DodgeAfterExplosionEffect::Explode, ExplosionId, Location);

	FTimerHandle TimerHandle;
	CachedCharacter->GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		TimerDelegate,
		FMath::Max(Delay, 0.f),
		false
	);
	PendingTimers.Add(ExplosionId, TimerHandle);
}

void UMA_DodgeAfterExplosionEffect::Explode(int32 ExplosionId, FVector Location)
{
	if (!CachedCharacter || !CachedCharacter->GetWorld()) return;

	UWorld* World = CachedCharacter->GetWorld();
	if (TObjectPtr<UNiagaraComponent>* VFXPtr = PendingPreExplosionVFX.Find(ExplosionId))
	{
		if (*VFXPtr)
		{
			(*VFXPtr)->ReleaseToPool();
			*VFXPtr = nullptr;
		}
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(CachedCharacter);

	const TSubclassOf<UDamageType> ResolvedDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	AActor* DamageCauser = CachedCharacter.Get();

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

	TArray<AActor*> OverlapActors;
	UKismetSystemLibrary::SphereOverlapActors(
		World,
		Location,
		ComputeEffectiveRadius(),
		ObjectTypes,
		nullptr,
		IgnoredActors,
		OverlapActors
	);

	UMA_CombatComponent* CombatComponent = CachedCharacter->GetMACombatComponent();
	const TArray<TObjectPtr<UMA_ProjectileEffect>>* ActiveEffects = CombatComponent
		? &CombatComponent->GetActiveProjectileEffects()
		: nullptr;

	const float ExplosionDamage = ComputeBaseDamage();
	const bool bCanDispatchCascade = bCanTriggerProjectileEffects && ActiveEffects && !ActiveEffects->IsEmpty();

	FMAEffectCascadeSource Source;
	Source.World = World;
	Source.Owner = CachedCharacter;
	Source.Instigator = CachedCharacter;
	Source.Controller = CachedCharacter->GetController();
	Source.DamageCauser = DamageCauser;
	Source.SourceActor = DamageCauser;
	Source.Effects = ActiveEffects;
	Source.CollisionProfileName = FName(TEXT("PlayerProjectile"));
	Source.SourceForward = CachedCharacter->GetActorForwardVector();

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

		const FVector ShotDirection = (Target->GetActorLocation() - Location).GetSafeNormal();
		FHitResult HitResult;
		HitResult.ImpactPoint = Target->GetActorLocation();

		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
			Target,
			ExplosionDamage,
			ShotDirection,
			HitResult,
			CachedCharacter->GetController(),
			DamageCauser,
			ResolvedDamageType
		);

		if (AppliedDamage > 0.f && bCanDispatchCascade)
		{
			FMAProjectileEventInfo Info;
			Info.Damage = AppliedDamage;
			Info.Pierce = 0;
			if (const AMA_PlayerStateBase* PlayerState = CachedCharacter->GetMAPlayerState())
			{
				const FMAPlayerStatSet& FinalStats = PlayerState->GetFinalStats();
				Info.Range = FinalStats.Range;
				Info.Scale = FinalStats.ProjectileScale;
				Info.ProjectileSpeed = FinalStats.ProjectileSpeed;
			}

			MAEffectCascade::DispatchHitEffects(*ActiveEffects, Target, Target->GetActorLocation(), Info, FMAEffectCascadeContext(), Source);
		}
	}

	if (ExplosionVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			World,
			ExplosionVFX,
			Location,
			FRotator::ZeroRotator,
			ExplosionVFXScale
		);
	}

	PendingPreExplosionVFX.Remove(ExplosionId);
	PendingTimers.Remove(ExplosionId);
}

float UMA_DodgeAfterExplosionEffect::ComputeBaseDamage() const
{
	if (!CachedCharacter) return 0.f;

	const AMA_PlayerStateBase* PS = CachedCharacter->GetMAPlayerState();
	if (!PS) return 0.f;

	return BaseDamage + PS->GetFinalStats().Damage * DamageReceiveMultiplier;
}

float UMA_DodgeAfterExplosionEffect::ComputeEffectiveRadius() const
{
	if (!CachedCharacter) return BaseRadius;

	const AMA_PlayerStateBase* PS = CachedCharacter->GetMAPlayerState();
	if (!PS) return BaseRadius;

	return FMath::Max(0.f, BaseRadius + PS->GetFinalStats().ProjectileScale * ProjectileScaleReceiveMultiplier);
}

UNiagaraComponent* UMA_DodgeAfterExplosionEffect::SpawnPreExplosionVFX(FVector Location) const
{
	if (!CachedCharacter || !CachedCharacter->GetWorld() || !PreExplosionVFX)
	{
		return nullptr;
	}

	const FName ScaleParameter = MAResolveDodgeAfterExplosionScaleParameterName(PreExplosionVFX);
	const bool bUseScaleParameter = !ScaleParameter.IsNone();
	const FVector SpawnScale = bUseScaleParameter ? FVector::OneVector : PreExplosionVFXScale;

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		CachedCharacter->GetWorld(),
		PreExplosionVFX,
		Location,
		FRotator::ZeroRotator,
		SpawnScale,
		false,
		false,
		ENCPoolMethod::ManualRelease
	);

	if (!NiagaraComp)
	{
		return nullptr;
	}

	if (bUseScaleParameter)
	{
		NiagaraComp->SetVariableFloat(ScaleParameter, MAGetDodgeAfterExplosionScaleScalar(PreExplosionVFXScale));
	}

	NiagaraComp->Activate(true);
	return NiagaraComp;
}
