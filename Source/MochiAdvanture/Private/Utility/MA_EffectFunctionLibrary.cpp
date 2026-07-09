// Fill out your copyright notice in the Description page of Project Settings.


#include "Utility/MA_EffectFunctionLibrary.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/CameraShakeSourceActor.h"
#include "Camera/CameraShakeSourceComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Room/MA_RoomRewardActor.h"
#include "Contents/MA_RewardItemPoolData.h"
#include "GameMode/MA_RunGameMode.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "GameFramework/Pawn.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Components/MA_CameraEffectComponent.h"
#include "Subsystem/MA_RunSubsystem.h"

namespace
{
	FTimerHandle GHitStopTimerHandle;
	TWeakObjectPtr<UMA_RewardItemPoolData> GCachedRewardItemPool;

	bool IsRewardCandidateValidForPlayer(TSoftClassPtr<AMA_RoomRewardActor> RewardClassPtr, AMA_CharacterBase* Player);

	UMA_RewardItemPoolData* ResolveRewardItemPool()
	{
		if (GCachedRewardItemPool.IsValid())
		{
			return GCachedRewardItemPool.Get();
		}

		const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
		UMA_RewardItemPoolData* ItemPool = Settings ? Settings->RewardItemPool.LoadSynchronous() : nullptr;
		GCachedRewardItemPool = ItemPool;
		return ItemPool;
	}

	TSoftClassPtr<AMA_RoomRewardActor> PickRewardClassFromPool(
		EMA_RewardRarity Rarity,
		AMA_CharacterBase* Player,
		UMA_RunSubsystem* RunSubsystem,
		const TSet<TSoftClassPtr<AMA_RoomRewardActor>>* PickedThisRound)
	{
		UMA_RewardItemPoolData* ItemPool = ResolveRewardItemPool();
		if (!ItemPool) return TSoftClassPtr<AMA_RoomRewardActor>();

		const bool bIsHeal = (Rarity == EMA_RewardRarity::Heal);

		TArray<TSoftClassPtr<AMA_RoomRewardActor>> Candidates;
		for (const auto& Pair : ItemPool->ItemRarityMap)
		{
			if (Pair.Value != Rarity) continue;
			if (!bIsHeal && RunSubsystem && RunSubsystem->IsRewardUnavailable(Pair.Key)) continue;
			if (PickedThisRound && PickedThisRound->Contains(Pair.Key)) continue;
			if (!IsRewardCandidateValidForPlayer(Pair.Key, Player)) continue;
			Candidates.Add(Pair.Key);
		}

		if (Candidates.IsEmpty()) return TSoftClassPtr<AMA_RoomRewardActor>();

		const int32 PickIdx = FMath::RandRange(0, Candidates.Num() - 1);
		return Candidates[PickIdx];
	}

	bool IsRewardCandidateValidForPlayer(TSoftClassPtr<AMA_RoomRewardActor> RewardClassPtr, AMA_CharacterBase* Player)
	{
		if (RewardClassPtr.IsNull())
		{
			return false;
		}

		TSubclassOf<AMA_RoomRewardActor> RewardClass = RewardClassPtr.LoadSynchronous();
		if (!RewardClass)
		{
			return false;
		}

		const AMA_RoomRewardActor* RewardCDO = RewardClass->GetDefaultObject<AMA_RoomRewardActor>();
		if (!RewardCDO)
		{
			return false;
		}

		if (!Player)
		{
			return true;
		}

		return RewardCDO->CanApplyRewardToCharacter(Player);
	}

	bool ContainsSetToken(const TMap<FGameplayTag, int32>& SetTokens, FGameplayTag RequiredSetToken)
	{
		if (!RequiredSetToken.IsValid())
		{
			return false;
		}

		const int32* Count = SetTokens.Find(RequiredSetToken);
		return Count && *Count > 0;
	}

	int32 FindRandomSetTokenGroupIndexForToken(const AMA_RoomRewardActor* RewardCDO, FGameplayTag RequiredSetToken)
	{
		if (!RewardCDO || !RequiredSetToken.IsValid())
		{
			return INDEX_NONE;
		}

		const TArray<FMA_RewardSetTokenGroup>& Groups = RewardCDO->GetRandomSetTokenGroups();
		for (int32 Index = 0; Index < Groups.Num(); ++Index)
		{
			if (ContainsSetToken(Groups[Index].SetTokens, RequiredSetToken))
			{
				return Index;
			}
		}

		return INDEX_NONE;
	}

	bool ResolveRewardFromClassWithSetToken(
		TSubclassOf<AMA_RoomRewardActor> RewardClass,
		FGameplayTag RequiredSetToken,
		FMA_ResolvedReward& OutReward,
		EMA_RewardRarity RolledRarity)
	{
		OutReward = FMA_ResolvedReward();
		if (!RewardClass || !RequiredSetToken.IsValid())
		{
			return false;
		}

		const AMA_RoomRewardActor* RewardCDO = RewardClass->GetDefaultObject<AMA_RoomRewardActor>();
		if (!RewardCDO)
		{
			return false;
		}

		int32 SelectedRandomSetTokenGroupIndex = INDEX_NONE;
		if (!ContainsSetToken(RewardCDO->GetSetTokens(), RequiredSetToken))
		{
			SelectedRandomSetTokenGroupIndex = FindRandomSetTokenGroupIndexForToken(RewardCDO, RequiredSetToken);
			if (SelectedRandomSetTokenGroupIndex == INDEX_NONE)
			{
				return false;
			}
		}
		else if (!RewardCDO->GetRandomSetTokenGroups().IsEmpty())
		{
			SelectedRandomSetTokenGroupIndex = RewardCDO->PickRandomSetTokenGroupIndex();
		}

		OutReward.RewardClass = RewardClass;
		OutReward.RolledRarity = RolledRarity;
		OutReward.RewardType = RewardCDO->GetRewardType();
		OutReward.ActiveSkillClass = RewardCDO->GetActiveSkillClass();
		OutReward.SelectedRandomSetTokenGroupIndex = SelectedRandomSetTokenGroupIndex;
		OutReward.EffectTokens = RewardCDO->GetEffectTokens();
		OutReward.SetTokens = RewardCDO->BuildSetTokensWithRandomGroup(SelectedRandomSetTokenGroupIndex);
		if (!ContainsSetToken(OutReward.SetTokens, RequiredSetToken))
		{
			return false;
		}

		OutReward.RewardInfo = RewardCDO->BuildRewardInfoForTokens(OutReward.EffectTokens, OutReward.SetTokens);
		return true;
	}

	bool IsEffectivePlayerStatAmount(EMA_PlayerStatType StatType, float Amount)
	{
		if (StatType == EMA_PlayerStatType::ProjectileCount || StatType == EMA_PlayerStatType::Pierce)
		{
			return FMath::RoundToInt(Amount) != 0;
		}

		return !FMath::IsNearlyZero(Amount);
	}

	bool GrantSpawnedRewardToPlayer(AMA_CharacterBase* Player, AMA_RoomRewardActor* RewardActor, FMA_RewardItemInfo& OutRewardInfo)
	{
		if (!IsValid(Player) || !IsValid(RewardActor))
		{
			return false;
		}

		RewardActor->DisableOwnInteraction();
		RewardActor->SetReadyImmediately();
		RewardActor->SetActorHiddenInGame(true);
		RewardActor->SetActorEnableCollision(false);

		OutRewardInfo = RewardActor->GetRewardInfo();
		if (!RewardActor->TryApplyRewardToCharacter(Player))
		{
			RewardActor->Destroy();
			return false;
		}

		if (OutRewardInfo.Rarity != EMA_RewardRarity::Heal)
		{
			if (UGameInstance* GI = Player->GetGameInstance())
			{
				if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
				{
					RewardActor->NotifyRunSubsystemOfCollection(RunSubsystem, RewardActor->GetClass(), Player);
				}
			}
		}

		RewardActor->OnRewardGranted(Player);
		RewardActor->OnRewardActorCollected.Broadcast(RewardActor);
		RewardActor->SetLifeSpan(2.f);

		return true;
	}

	bool FinalizeSpawnedRewardToPlayer(AMA_CharacterBase* Player, AMA_RoomRewardActor* RewardActor, FMA_RewardItemInfo& OutRewardInfo)
	{
		if (!IsValid(Player) || !IsValid(RewardActor))
		{
			return false;
		}

		RewardActor->DisableOwnInteraction();
		RewardActor->SetReadyImmediately();
		RewardActor->SetActorHiddenInGame(true);
		RewardActor->SetActorEnableCollision(false);

		OutRewardInfo = RewardActor->GetRewardInfo();
		if (OutRewardInfo.Rarity != EMA_RewardRarity::Heal)
		{
			if (UGameInstance* GI = Player->GetGameInstance())
			{
				if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
				{
					RewardActor->NotifyRunSubsystemOfCollection(RunSubsystem, RewardActor->GetClass(), Player);
				}
			}
		}

		RewardActor->OnRewardGranted(Player);
		RewardActor->OnRewardActorCollected.Broadcast(RewardActor);
		RewardActor->SetLifeSpan(2.f);
		return true;
	}

	UMA_CameraEffectComponent* FindPlayerCameraEffectComponent(const UObject* WorldContextObject)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
		if (!PC) return nullptr;

		APawn* Pawn = PC->GetPawn();
		if (!Pawn) return nullptr;

		return Pawn->FindComponentByClass<UMA_CameraEffectComponent>();
	}
}

void UMA_EffectFunctionLibrary::PlayHitStop(const UObject* WorldContextObject, float TimeDilation, float Duration, float RecoveryDuration, int32 RecoverySteps)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World) return;
	if (Duration <= 0.f) return;

	UGameplayStatics::SetGlobalTimeDilation(World, TimeDilation);

	TWeakObjectPtr<UWorld> WeakWorld(World);
	const float TimerDuration = Duration * TimeDilation;

	const bool bGradualRecovery = RecoverySteps > 0 && RecoveryDuration > 0.f;

	World->GetTimerManager().ClearTimer(GHitStopTimerHandle);
	World->GetTimerManager().SetTimer(
		GHitStopTimerHandle,
		FTimerDelegate::CreateLambda([WeakWorld, TimeDilation, RecoveryDuration, RecoverySteps, bGradualRecovery]()
		{
			UWorld* W = WeakWorld.Get();
			if (!W) return;

			if (!bGradualRecovery)
			{
				UGameplayStatics::SetGlobalTimeDilation(W, 1.f);
				return;
			}

			// 단계별 복구: 각 타이머가 다음 단계를 직접 예약
			const float StepRealInterval = RecoveryDuration / RecoverySteps;
			TSharedPtr<int32> StepCounter = MakeShared<int32>(1);

			TFunction<void()> ScheduleNextStep;
			TSharedPtr<TFunction<void()>> ScheduleNextStepPtr = MakeShared<TFunction<void()>>();

			*ScheduleNextStepPtr = [WeakWorld, TimeDilation, RecoverySteps, StepRealInterval, StepCounter, ScheduleNextStepPtr]()
			{
				UWorld* W2 = WeakWorld.Get();
				if (!W2) return;

				const int32 Step = *StepCounter;
				const float NewDilation = FMath::Lerp(TimeDilation, 1.f, (float)Step / RecoverySteps);
				UGameplayStatics::SetGlobalTimeDilation(W2, NewDilation);

				if (Step < RecoverySteps)
				{
					const float NextDilation = FMath::Lerp(TimeDilation, 1.f, (float)(Step + 1) / RecoverySteps);
					const float GameTimeInterval = FMath::Max(StepRealInterval * NextDilation, 0.001f);
					++(*StepCounter);

					TSharedPtr<TFunction<void()>> CapturedPtr = ScheduleNextStepPtr;
					W2->GetTimerManager().SetTimer(
						GHitStopTimerHandle,
						FTimerDelegate::CreateLambda([CapturedPtr]() { if (CapturedPtr && *CapturedPtr) (*CapturedPtr)(); }),
						GameTimeInterval,
						false
					);
				}
			};

			(*ScheduleNextStepPtr)();
		}),
		TimerDuration,
		false
	);
}

void UMA_EffectFunctionLibrary::PlayRandomSoundAtLocation(const UObject* WorldContextObject, const TArray<USoundBase*>& Sounds, FVector Location, float VolumeMultiplier, float PitchMultiplier)
{
	if (Sounds.IsEmpty()) return;

	USoundBase* Sound = Sounds[FMath::RandHelper(Sounds.Num())];
	if (!Sound) return;

	UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Sound, Location, VolumeMultiplier, PitchMultiplier);
}

FMAStatModifier UMA_EffectFunctionLibrary::MakePlayerStatModifier(EMA_PlayerStatType StatType, float Amount)
{
	FMAStatModifier Modifier;

	switch (StatType)
	{
	case EMA_PlayerStatType::MaxHealth:
		Modifier.MaxHealthAdd = Amount;
		break;
	case EMA_PlayerStatType::Damage:
		Modifier.DamageAdd = Amount;
		break;
	case EMA_PlayerStatType::AttackSpeed:
		Modifier.AttackSpeedAdd = Amount;
		break;
	case EMA_PlayerStatType::SkillCooldown:
		Modifier.SkillCooldownAdd = Amount;
		break;
	case EMA_PlayerStatType::ProjectileSpeed:
		Modifier.ProjectileSpeedAdd = Amount;
		break;
	case EMA_PlayerStatType::Range:
		Modifier.RangeAdd = Amount;
		break;
	case EMA_PlayerStatType::ProjectileCount:
		Modifier.ProjectileCountAdd = FMath::RoundToInt(Amount);
		break;
	case EMA_PlayerStatType::SpreadAngle:
		Modifier.SpreadAngleAdd = Amount;
		break;
	case EMA_PlayerStatType::MaxSpeed:
		Modifier.MaxSpeedAdd = Amount;
		break;
	case EMA_PlayerStatType::ProjectileScale:
		Modifier.ProjectileScaleAdd = Amount;
		break;
	case EMA_PlayerStatType::Pierce:
		Modifier.PierceAdd = FMath::RoundToInt(Amount);
		break;
	default:
		break;
	}

	return Modifier;
}

bool UMA_EffectFunctionLibrary::ApplyPlayerStatModifier(AMA_CharacterBase* Player, EMA_PlayerStatType StatType, float Amount)
{
	if (!IsValid(Player) || !IsEffectivePlayerStatAmount(StatType, Amount))
	{
		return false;
	}

	AMA_PlayerStateBase* PlayerState = Player->GetMAPlayerState();
	if (!IsValid(PlayerState))
	{
		return false;
	}

	PlayerState->AddStatModifier(MakePlayerStatModifier(StatType, Amount));
	return true;
}

bool UMA_EffectFunctionLibrary::TriggerCurrentWave(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return false;
	}

	AMA_RunGameMode* RunGameMode = World->GetAuthGameMode<AMA_RunGameMode>();
	if (!IsValid(RunGameMode) || RunGameMode->GetPendingTriggerWaveIndex() == INDEX_NONE)
	{
		return false;
	}

	RunGameMode->RequestNextWave();
	return true;
}

void UMA_EffectFunctionLibrary::ShakeCamera(const UObject* WorldContextObject, TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale)
{
	StartCameraShake(WorldContextObject, ShakeClass, ShakeScale);
}

UCameraShakeBase* UMA_EffectFunctionLibrary::StartCameraShake(const UObject* WorldContextObject, TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale)
{
	if (!ShakeClass) return nullptr;

	if (UMA_CameraEffectComponent* CameraEffectComponent = FindPlayerCameraEffectComponent(WorldContextObject))
	{
		return CameraEffectComponent->StartCameraShake(ShakeClass, ShakeScale);
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	if (!PC || !PC->PlayerCameraManager) return nullptr;

	return PC->PlayerCameraManager->StartCameraShake(ShakeClass, ShakeScale);
}

void UMA_EffectFunctionLibrary::StopCameraShake(UCameraShakeBase* ShakeInstance, bool bImmediately)
{
	if (!IsValid(ShakeInstance)) return;

	if (APlayerCameraManager* CameraManager = ShakeInstance->GetCameraManager())
	{
		CameraManager->StopCameraShake(ShakeInstance, bImmediately);
	}
}

void UMA_EffectFunctionLibrary::PlayWorldCameraShake(
	const UObject* WorldContextObject,
	TSubclassOf<UCameraShakeBase> ShakeClass,
	FVector Epicenter,
	float InnerRadius,
	float OuterRadius,
	float Falloff,
	bool bOrientShakeTowardsEpicenter)
{
	if (!ShakeClass) return;

	const float ClampedInnerRadius = FMath::Max(InnerRadius, 0.f);
	const float ClampedOuterRadius = FMath::Max(OuterRadius, ClampedInnerRadius);

	UGameplayStatics::PlayWorldCameraShake(
		WorldContextObject,
		ShakeClass,
		Epicenter,
		ClampedInnerRadius,
		ClampedOuterRadius,
		FMath::Max(Falloff, 0.f),
		bOrientShakeTowardsEpicenter);
}

UCameraShakeSourceComponent* UMA_EffectFunctionLibrary::StartWorldCameraShake(
	const UObject* WorldContextObject,
	TSubclassOf<UCameraShakeBase> ShakeClass,
	FVector Epicenter,
	float InnerRadius,
	float OuterRadius,
	float ShakeScale,
	bool bUseQuadraticFalloff)
{
	if (!ShakeClass) return nullptr;

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World) return nullptr;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraShakeSourceActor* SourceActor = World->SpawnActor<ACameraShakeSourceActor>(Epicenter, FRotator::ZeroRotator, SpawnParams);
	if (!IsValid(SourceActor)) return nullptr;

	UCameraShakeSourceComponent* SourceComp = SourceActor->GetCameraShakeSourceComponent();
	if (!IsValid(SourceComp))
	{
		SourceActor->Destroy();
		return nullptr;
	}

	SourceComp->CameraShake = ShakeClass;
	SourceComp->InnerAttenuationRadius = FMath::Max(InnerRadius, 0.f);
	SourceComp->OuterAttenuationRadius = FMath::Max(OuterRadius, SourceComp->InnerAttenuationRadius);
	SourceComp->Attenuation = bUseQuadraticFalloff ? ECameraShakeAttenuation::Quadratic : ECameraShakeAttenuation::Linear;
	SourceComp->bAutoStart = false;
	SourceComp->StartCameraShake(ShakeClass, ShakeScale);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
	{
		if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
		{
			const float Attenuation = SourceComp->GetAttenuationFactor(CameraManager->GetCameraLocation());
			if (Attenuation <= KINDA_SMALL_NUMBER)
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[CameraShake] StartWorldCameraShake attenuation is 0. Epicenter=%s Camera=%s Inner=%.1f Outer=%.1f"),
					*Epicenter.ToString(),
					*CameraManager->GetCameraLocation().ToString(),
					SourceComp->InnerAttenuationRadius,
					SourceComp->OuterAttenuationRadius);
			}
		}
	}

	return SourceComp;
}

void UMA_EffectFunctionLibrary::StopWorldCameraShake(UCameraShakeSourceComponent* ShakeSource, bool bImmediately, float CleanupDelay)
{
	if (!IsValid(ShakeSource)) return;

	AActor* SourceOwner = ShakeSource->GetOwner();
	ShakeSource->StopAllCameraShakes(bImmediately);

	if (IsValid(SourceOwner))
	{
		if (bImmediately)
		{
			SourceOwner->Destroy();
		}
		else
		{
			SourceOwner->SetLifeSpan(FMath::Max(CleanupDelay, 0.1f));
		}
	}
}

AMA_RoomRewardActor* UMA_EffectFunctionLibrary::SpawnRandomReward(
	const UObject* WorldContextObject,
	EMA_RewardRarity Rarity,
	FTransform SpawnTransform)
{
	return SpawnRewardFromPool(WorldContextObject, Rarity, SpawnTransform, nullptr, nullptr);
}

AMA_RoomRewardActor* UMA_EffectFunctionLibrary::SpawnAvailableReward(
	const UObject* WorldContextObject,
	EMA_RewardRarity Rarity,
	FTransform SpawnTransform)
{
	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}
	return SpawnRewardFromPool(WorldContextObject, Rarity, SpawnTransform, RunSubsystem, nullptr);
}

AMA_RoomRewardActor* UMA_EffectFunctionLibrary::SpawnRewardFromPool(
	const UObject* WorldContextObject,
	EMA_RewardRarity Rarity,
	FTransform SpawnTransform,
	UMA_RunSubsystem* RunSubsystem,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound)
{
	const TSoftClassPtr<AMA_RoomRewardActor> PickedRewardClass = PickRewardClassFromPool(Rarity, nullptr, RunSubsystem, InOutPickedThisRound);
	if (PickedRewardClass.IsNull()) return nullptr;

	TSubclassOf<AMA_RoomRewardActor> RewardClass = PickedRewardClass.LoadSynchronous();
	if (!RewardClass) return nullptr;

	AMA_RoomRewardActor* RewardActor = SpawnRewardActor(WorldContextObject, RewardClass, SpawnTransform);

	if (IsValid(RewardActor) && InOutPickedThisRound)
	{
		InOutPickedThisRound->Add(PickedRewardClass);
	}

	return RewardActor;
}

AMA_RoomRewardActor* UMA_EffectFunctionLibrary::SpawnRewardActor(
	const UObject* WorldContextObject,
	TSubclassOf<AMA_RoomRewardActor> RewardClass,
	FTransform SpawnTransform)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World || !RewardClass) return nullptr;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AMA_RoomRewardActor>(RewardClass, SpawnTransform, SpawnParams);
}

bool UMA_EffectFunctionLibrary::GrantRewardToPlayer(
	AMA_CharacterBase* Player,
	TSubclassOf<AMA_RoomRewardActor> RewardClass,
	FMA_RewardItemInfo& OutRewardInfo)
{
	OutRewardInfo = FMA_RewardItemInfo();
	if (!IsValid(Player))
	{
		return false;
	}

	FMA_ResolvedReward ResolvedReward;
	if (!ResolveRewardFromClass(RewardClass, ResolvedReward))
	{
		return false;
	}

	return GrantResolvedRewardToPlayer(Player, ResolvedReward, OutRewardInfo);
}

bool UMA_EffectFunctionLibrary::GrantResolvedRewardToPlayer(
	AMA_CharacterBase* Player,
	const FMA_ResolvedReward& ResolvedReward,
	FMA_RewardItemInfo& OutRewardInfo)
{
	OutRewardInfo = FMA_RewardItemInfo();
	if (!IsValid(Player) || !ResolvedReward.RewardClass)
	{
		return false;
	}

	AMA_RoomRewardActor* RewardActor = SpawnRewardActor(Player, ResolvedReward.RewardClass, Player->GetActorTransform());
	if (!IsValid(RewardActor))
	{
		return false;
	}

	RewardActor->SetResolvedRewardData(
		ResolvedReward.EffectTokens,
		ResolvedReward.SetTokens,
		ResolvedReward.SelectedRandomSetTokenGroupIndex);
	return GrantSpawnedRewardToPlayer(Player, RewardActor, OutRewardInfo);
}

bool UMA_EffectFunctionLibrary::FinalizeResolvedRewardToPlayer(
	AMA_CharacterBase* Player,
	const FMA_ResolvedReward& ResolvedReward,
	FMA_RewardItemInfo& OutRewardInfo)
{
	OutRewardInfo = FMA_RewardItemInfo();
	if (!IsValid(Player) || !ResolvedReward.RewardClass)
	{
		return false;
	}

	AMA_RoomRewardActor* RewardActor = SpawnRewardActor(Player, ResolvedReward.RewardClass, Player->GetActorTransform());
	if (!IsValid(RewardActor))
	{
		return false;
	}

	RewardActor->SetResolvedRewardData(
		ResolvedReward.EffectTokens,
		ResolvedReward.SetTokens,
		ResolvedReward.SelectedRandomSetTokenGroupIndex);
	return FinalizeSpawnedRewardToPlayer(Player, RewardActor, OutRewardInfo);
}

bool UMA_EffectFunctionLibrary::GrantAvailableRewardToPlayer(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	FMA_RewardItemInfo& OutRewardInfo)
{
	OutRewardInfo = FMA_RewardItemInfo();
	if (!IsValid(Player))
	{
		return false;
	}

	FMA_ResolvedReward ResolvedReward;
	if (!ResolveAvailableRewardForPlayer(Player, Rarity, ResolvedReward))
	{
		return false;
	}

	return GrantResolvedRewardToPlayer(Player, ResolvedReward, OutRewardInfo);
}

bool UMA_EffectFunctionLibrary::GetAvailableRewardForPlayer(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	TSubclassOf<AMA_RoomRewardActor>& OutRewardClass,
	FMA_RewardItemInfo& OutRewardInfo)
{
	return GetAvailableRewardForPlayerExcludingPicked(Player, Rarity, OutRewardClass, OutRewardInfo, nullptr);
}

bool UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayer(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	FMA_ResolvedReward& OutReward)
{
	return ResolveAvailableRewardForPlayerExcludingPicked(Player, Rarity, OutReward, nullptr);
}

bool UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerWithSetToken(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	FGameplayTag RequiredSetToken,
	FMA_ResolvedReward& OutReward)
{
	return ResolveAvailableRewardForPlayerWithSetTokenExcludingPicked(Player, Rarity, RequiredSetToken, OutReward, nullptr);
}

bool UMA_EffectFunctionLibrary::GetAvailableRewardForPlayerExcludingPicked(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	TSubclassOf<AMA_RoomRewardActor>& OutRewardClass,
	FMA_RewardItemInfo& OutRewardInfo,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound)
{
	OutRewardClass = nullptr;
	OutRewardInfo = FMA_RewardItemInfo();
	FMA_ResolvedReward ResolvedReward;
	if (!ResolveAvailableRewardForPlayerExcludingPicked(Player, Rarity, ResolvedReward, InOutPickedThisRound))
	{
		return false;
	}

	OutRewardClass = ResolvedReward.RewardClass;
	OutRewardInfo = ResolvedReward.RewardInfo;
	return true;
}

bool UMA_EffectFunctionLibrary::ResolveRewardFromClass(
	TSubclassOf<AMA_RoomRewardActor> RewardClass,
	FMA_ResolvedReward& OutReward,
	EMA_RewardRarity RolledRarity)
{
	OutReward = FMA_ResolvedReward();
	if (!RewardClass)
	{
		return false;
	}

	const AMA_RoomRewardActor* RewardCDO = RewardClass->GetDefaultObject<AMA_RoomRewardActor>();
	if (!RewardCDO)
	{
		return false;
	}

	OutReward.RewardClass = RewardClass;
	OutReward.RolledRarity = RolledRarity;
	OutReward.RewardType = RewardCDO->GetRewardType();
	OutReward.ActiveSkillClass = RewardCDO->GetActiveSkillClass();
	OutReward.SelectedRandomSetTokenGroupIndex = RewardCDO->PickRandomSetTokenGroupIndex();
	OutReward.EffectTokens = RewardCDO->GetEffectTokens();
	OutReward.SetTokens = RewardCDO->BuildSetTokensWithRandomGroup(OutReward.SelectedRandomSetTokenGroupIndex);
	OutReward.RewardInfo = RewardCDO->BuildRewardInfoForTokens(OutReward.EffectTokens, OutReward.SetTokens);
	return true;
}

bool UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerExcludingPicked(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	FMA_ResolvedReward& OutReward,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound)
{
	OutReward = FMA_ResolvedReward();
	if (!IsValid(Player))
	{
		return false;
	}

	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GI = Player->GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	const TSoftClassPtr<AMA_RoomRewardActor> PickedRewardClass = PickRewardClassFromPool(Rarity, Player, RunSubsystem, InOutPickedThisRound);
	if (PickedRewardClass.IsNull())
	{
		return false;
	}

	TSubclassOf<AMA_RoomRewardActor> RewardClass = PickedRewardClass.LoadSynchronous();
	if (!RewardClass)
	{
		return false;
	}

	if (!ResolveRewardFromClass(RewardClass, OutReward, Rarity))
	{
		return false;
	}

	if (InOutPickedThisRound)
	{
		InOutPickedThisRound->Add(PickedRewardClass);
	}
	return true;
}

bool UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerWithSetTokenExcludingPicked(
	AMA_CharacterBase* Player,
	EMA_RewardRarity Rarity,
	FGameplayTag RequiredSetToken,
	FMA_ResolvedReward& OutReward,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound)
{
	OutReward = FMA_ResolvedReward();
	if (!RequiredSetToken.IsValid())
	{
		return ResolveAvailableRewardForPlayerExcludingPicked(Player, Rarity, OutReward, InOutPickedThisRound);
	}

	if (!IsValid(Player))
	{
		return false;
	}

	UMA_RewardItemPoolData* ItemPool = ResolveRewardItemPool();
	if (!ItemPool)
	{
		return false;
	}

	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GI = Player->GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	const bool bIsHeal = (Rarity == EMA_RewardRarity::Heal);
	struct FResolvedThemedRewardCandidate
	{
		TSoftClassPtr<AMA_RoomRewardActor> RewardClassPtr;
		FMA_ResolvedReward Reward;
	};

	TArray<FResolvedThemedRewardCandidate> Candidates;
	for (const auto& Pair : ItemPool->ItemRarityMap)
	{
		if (Pair.Value != Rarity)
		{
			continue;
		}

		if (!bIsHeal && RunSubsystem && RunSubsystem->IsRewardUnavailable(Pair.Key))
		{
			continue;
		}

		if (InOutPickedThisRound && InOutPickedThisRound->Contains(Pair.Key))
		{
			continue;
		}

		if (!IsRewardCandidateValidForPlayer(Pair.Key, Player))
		{
			continue;
		}

		TSubclassOf<AMA_RoomRewardActor> RewardClass = Pair.Key.LoadSynchronous();
		if (!RewardClass)
		{
			continue;
		}

		FMA_ResolvedReward ResolvedReward;
		if (!ResolveRewardFromClassWithSetToken(RewardClass, RequiredSetToken, ResolvedReward, Rarity))
		{
			continue;
		}

		FResolvedThemedRewardCandidate Candidate;
		Candidate.RewardClassPtr = Pair.Key;
		Candidate.Reward = MoveTemp(ResolvedReward);
		Candidates.Add(MoveTemp(Candidate));
	}

	if (Candidates.IsEmpty())
	{
		return false;
	}

	const int32 PickIdx = FMath::RandRange(0, Candidates.Num() - 1);
	OutReward = Candidates[PickIdx].Reward;
	if (InOutPickedThisRound)
	{
		InOutPickedThisRound->Add(Candidates[PickIdx].RewardClassPtr);
	}
	return true;
}
