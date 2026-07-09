#include "Player/Effects/MA_EffectBase.h"
#include "Engine/World.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Player/MA_CharacterBase.h"
#include "TimerManager.h"

namespace
{
	const FName ScaleParameterName(TEXT("Scale"));
	const FName SizeParameterName(TEXT("_Size"));
	constexpr float MinEffectVFXVisibleScale = 0.1f;
	constexpr float EffectVFXMergeRadius = 100.f;
	constexpr float EffectVFXMergeWindowSeconds = 0.05f;

	struct FEffectVFXSpawnRecord
	{
		TWeakObjectPtr<UNiagaraSystem> System;
		FVector Location = FVector::ZeroVector;
		float TimeSeconds = 0.f;
	};

	struct FEffectVFXSpawnLimiterState
	{
		TArray<FEffectVFXSpawnRecord> RecentSpawns;
		TArray<TWeakObjectPtr<UNiagaraComponent>> ActiveComponents;
	};

	TMap<TWeakObjectPtr<UWorld>, FEffectVFXSpawnLimiterState> EffectVFXSpawnLimiterStates;
	TMap<UNiagaraSystem*, FName> ScaleParameterNameCache;

	bool HasFloatParameter(UNiagaraSystem* System, const TCHAR* ParameterName)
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

	FName ResolveScaleParameterName(UNiagaraSystem* System)
	{
		if (!System)
		{
			return NAME_None;
		}

		if (const FName* CachedName = ScaleParameterNameCache.Find(System))
		{
			return *CachedName;
		}

		FName ResolvedName = NAME_None;
		if (HasFloatParameter(System, TEXT("Scale")))
		{
			ResolvedName = ScaleParameterName;
		}
		else if (HasFloatParameter(System, TEXT("_Size")))
		{
			ResolvedName = SizeParameterName;
		}

		ScaleParameterNameCache.Add(System, ResolvedName);
		return ResolvedName;
	}

	float GetScaleScalar(const FVector& Scale)
	{
		return FMath::Max(Scale.X, FMath::Max(Scale.Y, Scale.Z));
	}

	int32 GetMaxActiveEffectVFX()
	{
		if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
		{
			return FMath::Max(0, Settings->MaxActiveEffectVFX);
		}

		return 40;
	}

	bool ShouldSkipEffectVFXSpawn(UWorld* World, UNiagaraSystem* System, const FVector& Location)
	{
		if (!World || !System)
		{
			return true;
		}

		FEffectVFXSpawnLimiterState& State = EffectVFXSpawnLimiterStates.FindOrAdd(World);
		for (int32 Index = State.ActiveComponents.Num() - 1; Index >= 0; --Index)
		{
			UNiagaraComponent* Component = State.ActiveComponents[Index].Get();
			if (!Component || !Component->IsActive())
			{
				State.ActiveComponents.RemoveAtSwap(Index);
			}
		}

		if (State.ActiveComponents.Num() >= GetMaxActiveEffectVFX())
		{
			return true;
		}

		const float Now = World->GetTimeSeconds();
		for (int32 Index = State.RecentSpawns.Num() - 1; Index >= 0; --Index)
		{
			const FEffectVFXSpawnRecord& Record = State.RecentSpawns[Index];
			if (!Record.System.IsValid() || Now - Record.TimeSeconds > EffectVFXMergeWindowSeconds)
			{
				State.RecentSpawns.RemoveAtSwap(Index);
				continue;
			}

			// if (Record.System.Get() == System
			// 	&& FVector::DistSquared2D(Record.Location, Location) <= FMath::Square(EffectVFXMergeRadius))
			// {
			// 	return true;
			// }
		}

		FEffectVFXSpawnRecord& NewRecord = State.RecentSpawns.AddDefaulted_GetRef();
		NewRecord.System = System;
		NewRecord.Location = Location;
		NewRecord.TimeSeconds = Now;
		return false;
	}

	void NotifyEffectVFXSpawned(UWorld* World, UNiagaraComponent* NiagaraComp)
	{
		if (!World || !NiagaraComp)
		{
			return;
		}

		FEffectVFXSpawnLimiterState& State = EffectVFXSpawnLimiterStates.FindOrAdd(World);
		State.ActiveComponents.Add(NiagaraComp);
	}
}

void UMA_EffectBase::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	if (!PassiveNiagaraEffect || !Character) return;

	USceneComponent* AttachTarget = bSpawnOnGround
		? static_cast<USceneComponent*>(Character->GetMesh())
		: Character->GetRootComponent();

	ActiveNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
		PassiveNiagaraEffect,
		AttachTarget,
		NAME_None,
		NiagaraOffset,
		FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget,
		false
	);
	if (ActiveNiagaraComp)
	{
		ActiveNiagaraComp->SetAbsolute(false, true, false);
		ApplyScaleToNiagaraComponent(ActiveNiagaraComp, PassiveNiagaraEffect, NiagaraScale);
	}
}

void UMA_EffectBase::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	DeactivateAndDestroyNiagaraComponent(ActiveNiagaraComp);
}

void UMA_EffectBase::DeactivateAndDestroyNiagaraComponent(TObjectPtr<UNiagaraComponent>& NiagaraComp) const
{
	UNiagaraComponent* ComponentToDestroy = NiagaraComp.Get();
	if (!ComponentToDestroy)
	{
		return;
	}

	NiagaraComp = nullptr;
	ComponentToDestroy->Deactivate();

	UWorld* World = ComponentToDestroy->GetWorld();
	if (!World)
	{
		ComponentToDestroy->DestroyComponent();
		return;
	}

	TWeakObjectPtr<UNiagaraComponent> WeakComponent(ComponentToDestroy);
	FTimerHandle DestroyTimerHandle;
	World->GetTimerManager().SetTimer(
		DestroyTimerHandle,
		FTimerDelegate::CreateLambda([WeakComponent]()
		{
			if (WeakComponent.IsValid())
			{
				WeakComponent->DestroyComponent();
			}
		}),
		NiagaraDestroyDelaySeconds,
		false
	);
}

void UMA_EffectBase::ApplyScaleToNiagaraComponent(UNiagaraComponent* NiagaraComp, UNiagaraSystem* System, FVector Scale)
{
	if (!NiagaraComp)
	{
		return;
	}

	const FName ScaleParameter = ResolveScaleParameterName(System);
	if (!ScaleParameter.IsNone())
	{
		NiagaraComp->SetVariableFloat(ScaleParameter, GetScaleScalar(Scale));
		NiagaraComp->SetRelativeScale3D(FVector::OneVector);
		return;
	}

	NiagaraComp->SetRelativeScale3D(Scale);
}

UNiagaraComponent* UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
	const UObject* WorldContextObject,
	UNiagaraSystem* System,
	FVector Location,
	FRotator Rotation,
	FVector Scale
)
{
	if (!WorldContextObject || !System)
	{
		return nullptr;
	}

	const FVector FinalScale = Scale;
	// if (GetScaleScalar(FinalScale) <= MinEffectVFXVisibleScale)
	// {
	// 	return nullptr;
	// }

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	if (ShouldSkipEffectVFXSpawn(World, System, Location))
	{
		return nullptr;
	}

	const FName ScaleParameter = ResolveScaleParameterName(System);
	const bool bUseScaleParameter = !ScaleParameter.IsNone();
	const FVector SpawnScale = bUseScaleParameter ? FVector::OneVector : FinalScale;

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		WorldContextObject,
		System,
		Location,
		Rotation,
		SpawnScale,
		true,
		false,
		ENCPoolMethod::AutoRelease
	);

	if (!NiagaraComp)
	{
		return nullptr;
	}

	NotifyEffectVFXSpawned(World, NiagaraComp);

	if (bUseScaleParameter)
	{
		NiagaraComp->SetVariableFloat(ScaleParameter, GetScaleScalar(FinalScale));
	}

	NiagaraComp->Activate(true);
	return NiagaraComp;
}

void UMA_EffectBase::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	if (Stack)
	{
		NiagaraScale += Stack->NiagaraScale;
		if (ActiveNiagaraComp)
		{
			ApplyScaleToNiagaraComponent(ActiveNiagaraComp, PassiveNiagaraEffect, NiagaraScale);
		}
	}
}
