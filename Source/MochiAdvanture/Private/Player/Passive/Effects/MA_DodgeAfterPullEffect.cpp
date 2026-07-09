#include "Player/Passive/Effects/MA_DodgeAfterPullEffect.h"

#include "AI/MA_AICharacterBase.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Utility/MA_CollisionChannels.h"

namespace
{
	const FName DodgeAfterPullScaleParameterName(TEXT("Scale"));
	const FName DodgeAfterPullSizeParameterName(TEXT("_Size"));

	bool MADodgeAfterPullHasFloatParameter(UNiagaraSystem* System, const TCHAR* ParameterName)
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

	FName MAResolveDodgeAfterPullScaleParameterName(UNiagaraSystem* System)
	{
		if (MADodgeAfterPullHasFloatParameter(System, TEXT("Scale")))
		{
			return DodgeAfterPullScaleParameterName;
		}

		if (MADodgeAfterPullHasFloatParameter(System, TEXT("_Size")))
		{
			return DodgeAfterPullSizeParameterName;
		}

		return NAME_None;
	}

	float MAGetDodgeAfterPullScaleScalar(const FVector& Scale)
	{
		return FMath::Max(Scale.X, FMath::Max(Scale.Y, Scale.Z));
	}
}

void UMA_DodgeAfterPullEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnDodgeStarted.AddDynamic(this, &UMA_DodgeAfterPullEffect::OnDodgeStarted);
}

void UMA_DodgeAfterPullEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnDodgeStarted.RemoveDynamic(this, &UMA_DodgeAfterPullEffect::OnDodgeStarted);
	}

	if (CachedCharacter && CachedCharacter->GetWorld())
	{
		for (TPair<int32, FTimerHandle>& Pair : PendingTimers)
		{
			CachedCharacter->GetWorld()->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	PendingTimers.Empty();
	ActivePulls.Empty();

	for (TPair<int32, TObjectPtr<UNiagaraComponent>>& Pair : PendingPrePullVFX)
	{
		if (Pair.Value)
		{
			Pair.Value->ReleaseToPool();
			Pair.Value = nullptr;
		}
	}
	PendingPrePullVFX.Empty();

	CachedCharacter = nullptr;
}

void UMA_DodgeAfterPullEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DodgeAfterPullEffect* Other = Cast<UMA_DodgeAfterPullEffect>(Stack);
	if (!Other) return;

	BaseRadius += Other->BaseRadius;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	MinPullSpeed += Other->MinPullSpeed;
	MaxPullSpeed += Other->MaxPullSpeed;
	PullUpwardStrength += Other->PullUpwardStrength;
	PrePullVFXScale += Other->PrePullVFXScale;
	PullVFXScale += Other->PullVFXScale;
	bOverrideXYVelocity = bOverrideXYVelocity || Other->bOverrideXYVelocity;
	bOverrideZVelocity = bOverrideZVelocity || Other->bOverrideZVelocity;

	if (Other->Delay > 0.f)
	{
		Delay = Other->Delay;
	}
	if (Other->PrePullVFX)
	{
		PrePullVFX = Other->PrePullVFX;
	}
	if (Other->PullVFX)
	{
		PullVFX = Other->PullVFX;
	}
}

void UMA_DodgeAfterPullEffect::OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character)
{
	Super::OnTick_Implementation(DeltaTime, Character);
	UpdateActivePulls(DeltaTime);
}

void UMA_DodgeAfterPullEffect::OnDodgeStarted()
{
	if (!CachedCharacter || !CachedCharacter->GetWorld()) return;

	const int32 PullId = NextPullId++;
	const FVector Location = CachedCharacter->GetActorLocation();

	if (UNiagaraComponent* VFXComp = SpawnPrePullVFX(Location))
	{
		PendingPrePullVFX.Add(PullId, VFXComp);
	}

	if (Delay <= 0.f)
	{
		PullEnemies(PullId, Location);
		return;
	}

	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &UMA_DodgeAfterPullEffect::PullEnemies, PullId, Location);

	FTimerHandle TimerHandle;
	CachedCharacter->GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		TimerDelegate,
		FMath::Max(Delay, 0.f),
		false
	);
	PendingTimers.Add(PullId, TimerHandle);
}

void UMA_DodgeAfterPullEffect::PullEnemies(int32 PullId, FVector Location)
{
	if (!CachedCharacter || !CachedCharacter->GetWorld()) return;

	UWorld* World = CachedCharacter->GetWorld();

	if (TObjectPtr<UNiagaraComponent>* VFXPtr = PendingPrePullVFX.Find(PullId))
	{
		if (*VFXPtr)
		{
			(*VFXPtr)->ReleaseToPool();
			*VFXPtr = nullptr;
		}
	}

	if (PullDuration <= 0.f)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DodgeAfterPullEffect] PullDuration must be greater than 0. Pull skipped."));
		PendingPrePullVFX.Remove(PullId);
		PendingTimers.Remove(PullId);
		return;
	}

	if (PullVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			World,
			PullVFX,
			Location,
			FRotator::ZeroRotator,
			PullVFXScale
		);
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(CachedCharacter);

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));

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

	FActivePullState& PullState = ActivePulls.FindOrAdd(PullId);
	PullState.Center = Location;
	PullState.ElapsedTime = 0.f;
	PullState.Targets.Empty();

	for (AActor* Target : OverlapActors)
	{
		AMA_AICharacterBase* AICharacter = Cast<AMA_AICharacterBase>(Target);
		if (!AICharacter || AICharacter->bIsBoss)
		{
			continue;
		}

		if (!AICharacter->Implements<UMA_DamagableInterface>() || !IMA_DamagableInterface::Execute_IsAlive(AICharacter))
		{
			continue;
		}

		PullState.Targets.Add(AICharacter);
		ApplyPullToTarget(AICharacter, Location);
	}

	if (PullState.Targets.IsEmpty())
	{
		ActivePulls.Remove(PullId);
	}

	PendingPrePullVFX.Remove(PullId);
	PendingTimers.Remove(PullId);
}

void UMA_DodgeAfterPullEffect::UpdateActivePulls(float DeltaTime)
{
	if (ActivePulls.IsEmpty())
	{
		return;
	}

	for (TMap<int32, FActivePullState>::TIterator It(ActivePulls); It; ++It)
	{
		FActivePullState& PullState = It.Value();
		PullState.ElapsedTime += DeltaTime;
		if (PullState.ElapsedTime >= PullDuration)
		{
			It.RemoveCurrent();
			continue;
		}

		for (int32 TargetIndex = PullState.Targets.Num() - 1; TargetIndex >= 0; --TargetIndex)
		{
			AMA_AICharacterBase* AICharacter = PullState.Targets[TargetIndex].Get();
			if (!AICharacter || AICharacter->bIsBoss
				|| !AICharacter->Implements<UMA_DamagableInterface>()
				|| !IMA_DamagableInterface::Execute_IsAlive(AICharacter))
			{
				PullState.Targets.RemoveAtSwap(TargetIndex);
				continue;
			}

			ApplyPullToTarget(AICharacter, PullState.Center);
		}

		if (PullState.Targets.IsEmpty())
		{
			It.RemoveCurrent();
		}
	}
}

void UMA_DodgeAfterPullEffect::ApplyPullToTarget(AMA_AICharacterBase* AICharacter, const FVector& Center) const
{
	if (!AICharacter || PullDuration <= 0.f)
	{
		return;
	}

	FVector PullDirection = Center - AICharacter->GetActorLocation();
	PullDirection.Z = 0.f;
	const float PullDistance = PullDirection.Size();
	if (PullDistance <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	PullDirection /= PullDistance;
	const float PullSpeed = FMath::Clamp(PullDistance / PullDuration, MinPullSpeed, MaxPullSpeed);
	FVector LaunchVelocity = PullDirection * PullSpeed;
	LaunchVelocity.Z = PullUpwardStrength;

	AICharacter->LaunchCharacter(LaunchVelocity, bOverrideXYVelocity, bOverrideZVelocity);
}

float UMA_DodgeAfterPullEffect::ComputeEffectiveRadius() const
{
	if (!CachedCharacter) return BaseRadius;

	const AMA_PlayerStateBase* PS = CachedCharacter->GetMAPlayerState();
	if (!PS) return BaseRadius;

	return FMath::Max(0.f, BaseRadius + PS->GetFinalStats().Range * RangeReceiveMultiplier);
}

UNiagaraComponent* UMA_DodgeAfterPullEffect::SpawnPrePullVFX(FVector Location) const
{
	if (!CachedCharacter || !CachedCharacter->GetWorld() || !PrePullVFX)
	{
		return nullptr;
	}

	const FName ScaleParameter = MAResolveDodgeAfterPullScaleParameterName(PrePullVFX);
	const bool bUseScaleParameter = !ScaleParameter.IsNone();
	const FVector SpawnScale = bUseScaleParameter ? FVector::OneVector : PrePullVFXScale;

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		CachedCharacter->GetWorld(),
		PrePullVFX,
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
		NiagaraComp->SetVariableFloat(ScaleParameter, MAGetDodgeAfterPullScaleScalar(PrePullVFXScale));
	}

	NiagaraComp->Activate(true);
	return NiagaraComp;
}
