#include "Player/Projectile/Effects/MA_DamageOverTimeOnHitEffect.h"

#include "Components/SceneComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"

UMA_DamageOverTimeOnHitEffect::UMA_DamageOverTimeOnHitEffect()
{
	bRequirePlayerDirectProjectile = true;
	bCanTriggerOtherEffects = false;
}

void UMA_DamageOverTimeOnHitEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Projectile;
	(void)Location;
	(void)Context;

	if (!CanDamageTarget(HitActor) || !Source.World)
	{
		return;
	}

	const float DamagePerTick = ComputeDamagePerTick(Info);
	if (!MAEffectCascade::CanApplyAdditionalDamage(DamagePerTick))
	{
		return;
	}

	ApplyDamageOverTime(HitActor, Source, DamagePerTick);
}

void UMA_DamageOverTimeOnHitEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);

	const UMA_DamageOverTimeOnHitEffect* Other = Cast<UMA_DamageOverTimeOnHitEffect>(Stack);
	if (!Other)
	{
		return;
	}

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	DamageInterval += Other->DamageInterval;
	Duration += Other->Duration;
	DamageOverTimeVFXScale += Other->DamageOverTimeVFXScale;
	bApplyInitialTick = Other->bApplyInitialTick;

	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}
	if (Other->DamageOverTimeVFX)
	{
		DamageOverTimeVFX = Other->DamageOverTimeVFX;
	}
}

void UMA_DamageOverTimeOnHitEffect::BeginDestroy()
{
	ClearAllDamageOverTime();
	Super::BeginDestroy();
}

float UMA_DamageOverTimeOnHitEffect::ComputeDamagePerTick(const FMAProjectileEventInfo& Info) const
{
	return BaseDamage + Info.Damage * DamageReceiveMultiplier;
}

void UMA_DamageOverTimeOnHitEffect::ApplyDamageOverTime(AActor* Target, const FMAEffectCascadeSource& Source, float DamagePerTick)
{
	const TWeakObjectPtr<AActor> TargetKey(Target);
	if (BurningTargets.Contains(TargetKey))
	{
		RefreshDamageOverTime(TargetKey, Source, DamagePerTick);
		return;
	}

	StartDamageOverTime(Target, Source, DamagePerTick);
}

void UMA_DamageOverTimeOnHitEffect::RefreshDamageOverTime(TWeakObjectPtr<AActor> TargetKey, const FMAEffectCascadeSource& Source, float DamagePerTick)
{
	FMADamageOverTimeOnHitState* State = BurningTargets.Find(TargetKey);
	if (!State || !Source.World)
	{
		return;
	}

	State->TimerWorld = Source.World;
	if (DamagePerTick > State->DamagePerTick)
	{
		State->Controller = Source.Controller;
		State->InstigatorPawn = Source.Instigator;
		State->DamageCauser = Source.DamageCauser ? Source.DamageCauser : Source.SourceActor;
		State->DamagePerTick = DamagePerTick;
	}

	if (AActor* Target = TargetKey.Get())
	{
		SpawnVFXIfNeeded(Target, *State);
	}

	RestartTickTimer(TargetKey, *State);
	RestartExpireTimer(TargetKey, *State);
}

void UMA_DamageOverTimeOnHitEffect::StartDamageOverTime(AActor* Target, const FMAEffectCascadeSource& Source, float DamagePerTick)
{
	if (!Target || !Source.World)
	{
		return;
	}

	const TWeakObjectPtr<AActor> TargetKey(Target);
	FMADamageOverTimeOnHitState& State = BurningTargets.Add(TargetKey);
	State.TimerWorld = Source.World;
	State.Controller = Source.Controller;
	State.InstigatorPawn = Source.Instigator;
	State.DamageCauser = Source.DamageCauser ? Source.DamageCauser : Source.SourceActor;
	State.DamagePerTick = DamagePerTick;

	SpawnVFXIfNeeded(Target, State);

	if (bApplyInitialTick)
	{
		ApplyDamageTick(TargetKey);
	}

	RestartTickTimer(TargetKey, State);
	RestartExpireTimer(TargetKey, State);
}

void UMA_DamageOverTimeOnHitEffect::RestartTickTimer(TWeakObjectPtr<AActor> TargetKey, FMADamageOverTimeOnHitState& State)
{
	UWorld* World = State.TimerWorld.Get();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(State.TickTimerHandle);
	World->GetTimerManager().SetTimer(
		State.TickTimerHandle,
		FTimerDelegate::CreateUObject(this, &UMA_DamageOverTimeOnHitEffect::ApplyDamageTick, TargetKey),
		FMath::Max(DamageInterval, 0.05f),
		true
	);
}

void UMA_DamageOverTimeOnHitEffect::RestartExpireTimer(TWeakObjectPtr<AActor> TargetKey, FMADamageOverTimeOnHitState& State)
{
	UWorld* World = State.TimerWorld.Get();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(State.ExpireTimerHandle);
	if (Duration > 0.f)
	{
		World->GetTimerManager().SetTimer(
			State.ExpireTimerHandle,
			FTimerDelegate::CreateUObject(this, &UMA_DamageOverTimeOnHitEffect::RemoveDamageOverTime, TargetKey),
			Duration,
			false
		);
	}
}

void UMA_DamageOverTimeOnHitEffect::ApplyDamageTick(TWeakObjectPtr<AActor> TargetKey)
{
	FMADamageOverTimeOnHitState* State = BurningTargets.Find(TargetKey);
	AActor* Target = TargetKey.Get();
	if (!State || !CanDamageTarget(Target))
	{
		RemoveDamageOverTime(TargetKey);
		return;
	}

	if (!MAEffectCascade::CanApplyAdditionalDamage(State->DamagePerTick))
	{
		return;
	}

	float DamageToApply = State->DamagePerTick;
	if (const APawn* InstigatorPawn = State->InstigatorPawn.Get())
	{
		if (const AMA_PlayerStateBase* PlayerState = InstigatorPawn->GetPlayerState<AMA_PlayerStateBase>())
		{
			DamageToApply = PlayerState->ApplyDamageTypeScale(State->DamagePerTick, DamageTypeClass);
		}
	}

	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());

	UGameplayStatics::ApplyDamage(
		Target,
		DamageToApply,
		State->Controller.Get(),
		State->DamageCauser.Get(),
		EffectiveDamageType
	);
}

void UMA_DamageOverTimeOnHitEffect::RemoveDamageOverTime(TWeakObjectPtr<AActor> TargetKey)
{
	FMADamageOverTimeOnHitState State;
	if (!BurningTargets.RemoveAndCopyValue(TargetKey, State))
	{
		return;
	}

	if (UWorld* World = State.TimerWorld.Get())
	{
		World->GetTimerManager().ClearTimer(State.TickTimerHandle);
		World->GetTimerManager().ClearTimer(State.ExpireTimerHandle);
	}

	if (UNiagaraComponent* VFXComp = State.VFXComp.Get())
	{
		VFXComp->ReleaseToPool();
	}
}

void UMA_DamageOverTimeOnHitEffect::ClearAllDamageOverTime()
{
	for (TPair<TWeakObjectPtr<AActor>, FMADamageOverTimeOnHitState>& Entry : BurningTargets)
	{
		FMADamageOverTimeOnHitState& State = Entry.Value;
		if (UWorld* World = State.TimerWorld.Get())
		{
			World->GetTimerManager().ClearTimer(State.TickTimerHandle);
			World->GetTimerManager().ClearTimer(State.ExpireTimerHandle);
		}

		if (UNiagaraComponent* VFXComp = State.VFXComp.Get())
		{
			VFXComp->ReleaseToPool();
		}
	}

	BurningTargets.Empty();
}

bool UMA_DamageOverTimeOnHitEffect::CanDamageTarget(AActor* Target) const
{
	if (!Target || !Target->Implements<UMA_DamagableInterface>())
	{
		return false;
	}

	return IMA_DamagableInterface::Execute_IsAlive(Target);
}

void UMA_DamageOverTimeOnHitEffect::SpawnVFXIfNeeded(AActor* Target, FMADamageOverTimeOnHitState& State)
{
	if (!DamageOverTimeVFX || State.VFXComp.IsValid() || !Target)
	{
		return;
	}

	USceneComponent* AttachTarget = Target->GetRootComponent();
	if (!AttachTarget)
	{
		return;
	}

	State.VFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
		DamageOverTimeVFX,
		AttachTarget,
		NAME_None,
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget,
		false,
		true,
		ENCPoolMethod::ManualRelease
	);

	if (State.VFXComp.IsValid())
	{
		ApplyScaleToNiagaraComponent(State.VFXComp.Get(), DamageOverTimeVFX, DamageOverTimeVFXScale);
	}
}
