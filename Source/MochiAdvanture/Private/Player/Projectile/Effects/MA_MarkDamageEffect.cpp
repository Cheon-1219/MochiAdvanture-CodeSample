#include "Player/Projectile/Effects/MA_MarkDamageEffect.h"

#include "AI/MA_AICharacterBase.h"
#include "Components/SceneComponent.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"

void UMA_MarkDamageEffect::OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	OnProjectileHitWithSource(HitActor, Projectile, Location, Info, Context, FMAEffectCascadeSource::FromProjectile(Projectile));
}

void UMA_MarkDamageEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Projectile;

	if (!HitActor || !Source.World || !HitActor->Implements<UMA_DamagableInterface>())
	{
		return;
	}

	if (const AMA_AICharacterBase* AI = Cast<AMA_AICharacterBase>(HitActor))
	{
		if (AI->GetAIStats().Health <= 0.f)
		{
			return;
		}
	}

	const TWeakObjectPtr<AActor> TargetKey(HitActor);
	if (MarkedTargets.Contains(TargetKey))
	{
		ConsumeMark(HitActor, Location, Info, Context, Source);
		return;
	}

	AddMark(HitActor, Source);
}

void UMA_MarkDamageEffect::AddMark(AActor* Target, const FMAEffectCascadeSource& Source)
{
	if (!Target || !Source.World)
	{
		return;
	}

	const TWeakObjectPtr<AActor> TargetKey(Target);
	FMAMarkDamageState& State = MarkedTargets.Add(TargetKey);
	State.TimerWorld = Source.World;

	if (MarkVFX && MarkVFXScale.GetMax() > 0.2f)
	{
		USceneComponent* AttachTarget = Target->GetRootComponent();
		if (AttachTarget)
		{
			State.MarkVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
				MarkVFX,
				AttachTarget,
				NAME_None,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget,
				false,
				true,
				ENCPoolMethod::ManualRelease
			);
			if (State.MarkVFXComp.IsValid())
			{
				ApplyScaleToNiagaraComponent(State.MarkVFXComp.Get(), MarkVFX, MarkVFXScale);
			}
		}
	}

	UWorld* World = State.TimerWorld.Get();
	if (MarkDuration > 0.f && World)
	{
		FTimerDelegate TimerDelegate = FTimerDelegate::CreateUObject(
			this,
			&UMA_MarkDamageEffect::RemoveMark,
			TargetKey
		);
		World->GetTimerManager().SetTimer(
			State.ExpireTimerHandle,
			TimerDelegate,
			MarkDuration,
			false
		);
	}
}

void UMA_MarkDamageEffect::ConsumeMark(AActor* Target, const FVector& Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	if (!Target || !Source.World)
	{
		return;
	}

	const float BonusDamage = DamageAmount + Info.Damage * DamageReceiveMultiplier;

	if (!MAEffectCascade::CanApplyAdditionalDamage(BonusDamage))
	{
		return;
	}

	const AMA_CharacterBase* InstigatorCharacter = Cast<AMA_CharacterBase>(Source.Instigator);
	const AMA_PlayerStateBase* InstigatorPlayerState = InstigatorCharacter ? InstigatorCharacter->GetMAPlayerState() : nullptr;
	const float DamageToApply = (DamageTypeClass && InstigatorPlayerState)
		? InstigatorPlayerState->ApplyDamageTypeScale(BonusDamage, DamageTypeClass)
		: BonusDamage;
	if (!MAEffectCascade::CanApplyAdditionalDamage(DamageToApply))
	{
		return;
	}

	RemoveMark(TWeakObjectPtr<AActor>(Target));

	const FVector SourceLocation = Source.SourceActor ? Source.SourceActor->GetActorLocation() : Location;
	const FVector ShotDirection = (Target->GetActorLocation() - SourceLocation).GetSafeNormal();
	FHitResult HitResult;
	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
		Target,
		DamageToApply,
		ShotDirection,
		HitResult,
		Source.Controller,
		Source.DamageCauser ? Source.DamageCauser : Source.SourceActor,
		EffectiveDamageType
	);

	if (AppliedDamage <= 0.f)
	{
		return;
	}

	if (TriggerVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			Source.World,
			TriggerVFX,
			Location,
			FRotator::ZeroRotator,
			TriggerVFXScale
		);
	}

	if (Source.Effects && CanTriggerOtherEffects())
	{
		FMAProjectileEventInfo MarkInfo = Info;
		MarkInfo.Damage = AppliedDamage;
		MAEffectCascade::DispatchHitEffects(*Source.Effects, Target, Location, MarkInfo, Context, Source);
	}
}

void UMA_MarkDamageEffect::RemoveMark(TWeakObjectPtr<AActor> Target)
{
	FMAMarkDamageState State;
	if (!MarkedTargets.RemoveAndCopyValue(Target, State))
	{
		return;
	}

	if (UWorld* World = State.TimerWorld.Get())
	{
		World->GetTimerManager().ClearTimer(State.ExpireTimerHandle);
	}

	if (UNiagaraComponent* MarkComp = State.MarkVFXComp.Get())
	{
		MarkComp->ReleaseToPool();
	}
}

void UMA_MarkDamageEffect::ClearAllMarks()
{
	for (auto& Pair : MarkedTargets)
	{
		FMAMarkDamageState& State = Pair.Value;

		if (UWorld* World = State.TimerWorld.Get())
		{
			World->GetTimerManager().ClearTimer(State.ExpireTimerHandle);
		}

		if (UNiagaraComponent* MarkComp = State.MarkVFXComp.Get())
		{
			MarkComp->ReleaseToPool();
		}
	}

	MarkedTargets.Empty();
}

void UMA_MarkDamageEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_MarkDamageEffect* Other = Cast<UMA_MarkDamageEffect>(Stack);
	if (!Other)
	{
		return;
	}

	MarkDuration += Other->MarkDuration;
	DamageAmount += Other->DamageAmount;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	MarkVFXScale += Other->MarkVFXScale;
	TriggerVFXScale += Other->TriggerVFXScale;

	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	if (Other->MarkVFX)
	{
		MarkVFX = Other->MarkVFX;
	}

	if (Other->TriggerVFX)
	{
		TriggerVFX = Other->TriggerVFX;
	}
}

void UMA_MarkDamageEffect::BeginDestroy()
{
	ClearAllMarks();
	Super::BeginDestroy();
}
