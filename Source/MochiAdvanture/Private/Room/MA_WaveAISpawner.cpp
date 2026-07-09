#include "Room/MA_WaveAISpawner.h"

#include "AI/MA_AICharacterBase.h"
#include "Components/SceneComponent.h"
#include "GameMode/MA_RunGameMode.h"
#include "Interface/MA_RoomEnemyInterface.h"
#include "Subsystem/MA_RunSubsystem.h"

AMA_WaveAISpawner::AMA_WaveAISpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootComp);
}

void AMA_WaveAISpawner::BeginPlay()
{
	Super::BeginPlay();

	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnWaveStarted.AddDynamic(this, &AMA_WaveAISpawner::HandleWaveStarted);
		GM->OnWaveEnded.AddDynamic(this, &AMA_WaveAISpawner::HandleWaveEnded);
		GM->OnRoomCleared.AddDynamic(this, &AMA_WaveAISpawner::HandleRoomCleared);
		GM->OnRoomTransitionStarted.AddDynamic(this, &AMA_WaveAISpawner::HandleRoomTransitionStarted);
	}

	if (TargetWaveIndex == -1)
	{
		StartSpawning();
	}
}

void AMA_WaveAISpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearSpawnTimer();

	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnWaveStarted.RemoveDynamic(this, &AMA_WaveAISpawner::HandleWaveStarted);
		GM->OnWaveEnded.RemoveDynamic(this, &AMA_WaveAISpawner::HandleWaveEnded);
		GM->OnRoomCleared.RemoveDynamic(this, &AMA_WaveAISpawner::HandleRoomCleared);
		GM->OnRoomTransitionStarted.RemoveDynamic(this, &AMA_WaveAISpawner::HandleRoomTransitionStarted);
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_WaveAISpawner::StartSpawning()
{
	if (bSpawningEnabled)
	{
		return;
	}

	if (!SpawnAIClass || MaxAliveCount <= 0)
	{
		return;
	}

	bSpawningEnabled = true;
	TotalSpawnedCount = 0;
	OnSpawnerStarted();

	if (bSpawnImmediatelyOnWaveStart)
	{
		SpawnOneAI();
	}

	ScheduleNextSpawn();
}

void AMA_WaveAISpawner::StopSpawning()
{
	if (!bSpawningEnabled && !GetWorldTimerManager().IsTimerActive(SpawnTimerHandle))
	{
		return;
	}

	bSpawningEnabled = false;
	ClearSpawnTimer();
	OnSpawnerStopped();
}

void AMA_WaveAISpawner::StopSpawningAndKillSpawnedAI()
{
	StopSpawning();
	PruneSpawnedAI();

	for (AMA_AICharacterBase* SpawnedAI : SpawnedAIs)
	{
		if (!IsValid(SpawnedAI))
		{
			continue;
		}

		if (SpawnedAI->GetClass()->ImplementsInterface(UMA_RoomEnemyInterface::StaticClass()))
		{
			IMA_RoomEnemyInterface::Execute_ForceKill(SpawnedAI);
		}
	}

	SpawnedAIs.Reset();
}

int32 AMA_WaveAISpawner::GetAliveSpawnedAICount() const
{
	int32 AliveCount = 0;
	for (AMA_AICharacterBase* SpawnedAI : SpawnedAIs)
	{
		if (IsValid(SpawnedAI)
			&& SpawnedAI->GetClass()->ImplementsInterface(UMA_RoomEnemyInterface::StaticClass())
			&& IMA_RoomEnemyInterface::Execute_IsAlive(SpawnedAI))
		{
			AliveCount++;
		}
	}

	return AliveCount;
}

void AMA_WaveAISpawner::HandleWaveStarted(int32 WaveIndex, int32 TotalWaves)
{
	if (TargetWaveIndex == -1)
	{
		return;
	}

	if (WaveIndex != TargetWaveIndex)
	{
		return;
	}

	StartSpawning();
}

void AMA_WaveAISpawner::HandleWaveEnded(int32 WaveIndex, int32 TotalWaves)
{
	if (TargetWaveIndex == -1)
	{
		return;
	}

	if (WaveIndex != TargetWaveIndex)
	{
		return;
	}

	StopSpawningAndKillSpawnedAI();
}

void AMA_WaveAISpawner::HandleRoomCleared()
{
	StopSpawningAndKillSpawnedAI();
}

void AMA_WaveAISpawner::HandleRoomTransitionStarted(FName NextLevelName)
{
	StopSpawningAndKillSpawnedAI();
}

void AMA_WaveAISpawner::SpawnOneAI()
{
	if (!bSpawningEnabled || !SpawnAIClass || MaxAliveCount <= 0)
	{
		return;
	}

	if (MaxTotalSpawnCount >= 0 && TotalSpawnedCount >= MaxTotalSpawnCount)
	{
		StopSpawning();
		return;
	}

	PruneSpawnedAI();
	if (GetAliveSpawnedAICount() >= MaxAliveCount)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AMA_AICharacterBase* SpawnedAI = World->SpawnActor<AMA_AICharacterBase>(
		SpawnAIClass,
		GetActorTransform(),
		SpawnParams
	);

	if (!IsValid(SpawnedAI))
	{
		return;
	}

	ApplyCurseEnhancementIfRolled(SpawnedAI);
	SpawnedAI->SetSoulDropRange(0, 0);
	SpawnedAI->SetExperienceReward(0);
	SpawnedAI->SetLuckyChestDropEnabled(false);
	SpawnedAIs.Add(SpawnedAI);
	TotalSpawnedCount++;
	OnAISpawned(SpawnedAI);
}

void AMA_WaveAISpawner::ApplyCurseEnhancementIfRolled(AMA_AICharacterBase* SpawnedAI) const
{
	if (!IsValid(SpawnedAI) || SpawnedAI->bIsBoss)
	{
		return;
	}

	const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (!IsValid(GI))
	{
		return;
	}

	UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!IsValid(RunSubsystem))
	{
		return;
	}

	FMA_RunCurseEnhancement Enhancement;
	if (!RunSubsystem->RollCurseEnhancement(Enhancement))
	{
		return;
	}

	SpawnedAI->ApplyCurseEnhancement(
		Enhancement.HealthMultiplier,
		Enhancement.DamageMultiplier,
		Enhancement.ScaleMultiplier,
		Enhancement.SpeedMultiplier);
}

void AMA_WaveAISpawner::HandleSpawnTimerElapsed()
{
	SpawnOneAI();
	ScheduleNextSpawn();
}

void AMA_WaveAISpawner::ScheduleNextSpawn()
{
	ClearSpawnTimer();

	if (!bSpawningEnabled)
	{
		return;
	}

	if (MaxTotalSpawnCount >= 0 && TotalSpawnedCount >= MaxTotalSpawnCount)
	{
		StopSpawning();
		return;
	}

	GetWorldTimerManager().SetTimer(
		SpawnTimerHandle,
		this,
		&AMA_WaveAISpawner::HandleSpawnTimerElapsed,
		GetNextSpawnDelay(),
		false
	);
}

void AMA_WaveAISpawner::ClearSpawnTimer()
{
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
}

void AMA_WaveAISpawner::PruneSpawnedAI()
{
	SpawnedAIs.RemoveAll([](const TObjectPtr<AMA_AICharacterBase>& SpawnedAI)
	{
		if (!IsValid(SpawnedAI))
		{
			return true;
		}

		if (!SpawnedAI->GetClass()->ImplementsInterface(UMA_RoomEnemyInterface::StaticClass()))
		{
			return false;
		}

		return !IMA_RoomEnemyInterface::Execute_IsAlive(SpawnedAI);
	});
}

float AMA_WaveAISpawner::GetNextSpawnDelay() const
{
	if (!bUseRandomInterval)
	{
		return FMath::Max(0.01f, SpawnInterval);
	}

	const float Min = FMath::Min(RandomIntervalRange.Min, RandomIntervalRange.Max);
	const float Max = FMath::Max(RandomIntervalRange.Min, RandomIntervalRange.Max);
	return FMath::Max(0.01f, FMath::FRandRange(Min, Max));
}
