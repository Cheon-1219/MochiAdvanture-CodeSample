#include "GameMode/MA_RunGameMode.h"

#include "Room/MA_RoomAnchor.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Room/MA_LuckyTreasureChestActor.h"
#include "Room/MA_ActiveSkillRoomRewardActor.h"
#include "Room/MA_RoomChoicePortal.h"
#include "Room/MA_RoomRewardActor.h"
#include "Room/MA_RoomExitPortal.h"
#include "Room/MA_RoomPressureGhost.h"
#include "Subsystem/MA_PlayerProgressSubsystem.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "AI/MA_AICharacterBase.h"
#include "Contents/MA_BaseNPC.h"
#include "Contents/MA_ElementVisualData.h"
#include "Contents/MA_RarityColorData.h"
#include "Contents/MA_RewardItemPoolData.h"
#include "Contents/MA_RewardRarityWeightData.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"
#include "Contents/MA_SetEffectDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Interface/MA_RoomClearCleanupInterface.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "UI/MA_RewardChoiceWidget.h"
#include "Utility/MA_EffectFunctionLibrary.h"
#include "Algo/RandomShuffle.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Subsystem/MA_BGMSubsystem.h"

AMA_RunGameMode::AMA_RunGameMode()
{
	PrimaryActorTick.bCanEverTick = false;
	PressureGhostClass = AMA_RoomPressureGhost::StaticClass();
}

void AMA_RunGameMode::BeginPlay()
{
	Super::BeginPlay();
	CacheRewardChoiceAssets();

	if (AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Player->OnDead.AddDynamic(this, &AMA_RunGameMode::HandlePlayerDead);
	}
}

void AMA_RunGameMode::CacheRewardChoiceAssets()
{
	ResolveRewardRarityWeightData();
	ResolveRewardChoiceWidgetClass();

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!Settings)
	{
		return;
	}

	if (!CachedRewardItemPool)
	{
		CachedRewardItemPool = Settings->RewardItemPool.LoadSynchronous();
	}
	if (!CachedRewardTokenPayloadData)
	{
		CachedRewardTokenPayloadData = Settings->RewardTokenPayloadData.LoadSynchronous();
	}
	if (!CachedRarityColorData)
	{
		CachedRarityColorData = Settings->RarityColorData.LoadSynchronous();
	}
	if (!CachedElementVisualData)
	{
		CachedElementVisualData = Settings->ElementVisualData.LoadSynchronous();
	}
	if (!CachedSetEffectData)
	{
		CachedSetEffectData = Settings->SetEffectData.LoadSynchronous();
	}
}

void AMA_RunGameMode::HandlePlayerDead()
{
	GetWorldTimerManager().SetTimer(DeathTimerHandle, this, &AMA_RunGameMode::StartDeathFade, DeathFadeDelay, false);
}

void AMA_RunGameMode::StartDeathFade()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, DeathFadeDuration, FLinearColor::Black, false, true);
		}
	}
	GetWorldTimerManager().SetTimer(DeathTimerHandle, this, &AMA_RunGameMode::OpenResultLevel, DeathFadeDuration, false);
}

void AMA_RunGameMode::OpenResultLevel()
{
	if (ResultLevel.IsNull()) return;

	if (UMA_BGMSubsystem* BGM = GetGameInstance()->GetSubsystem<UMA_BGMSubsystem>())
	{
		BGM->StopBGM();
	}

	const FName LevelName = FName(*FPackageName::ObjectPathToPackageName(ResultLevel.ToString()));
	UGameplayStatics::OpenLevel(this, LevelName);
}

// ─────────────────────────────────────────────────────────────
//  Enemy Registration
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::RegisterEnemy(AActor* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}

	const bool bAlreadyTracked = ActiveEnemies.ContainsByPredicate([Enemy](const TWeakObjectPtr<AActor>& Ptr)
	{
		return Ptr.Get() == Enemy;
	});
	ActiveEnemies.AddUnique(TWeakObjectPtr<AActor>(Enemy));
	if (!bAlreadyTracked)
	{
		OnEnemyRegistered.Broadcast(Enemy);
	}

	if (AMA_AICharacterBase* AIChar = Cast<AMA_AICharacterBase>(Enemy))
	{
		if (AIChar->bIsBoss)
		{
			OnBossSpawned.Broadcast(AIChar);
		}
	}
}

void AMA_RunGameMode::NotifyEnemyDied(AActor* Enemy)
{
	bool bWasTrackedEnemy = false;
	ActiveEnemies.RemoveAll([Enemy](const TWeakObjectPtr<AActor>& Ptr)
	{
		return !Ptr.IsValid();
	});

	ActiveEnemies.RemoveAll([Enemy, &bWasTrackedEnemy](const TWeakObjectPtr<AActor>& Ptr)
	{
		const bool bMatchesEnemy = Ptr.Get() == Enemy;
		if (bMatchesEnemy)
		{
			bWasTrackedEnemy = true;
		}
		return bMatchesEnemy;
	});

	if (!bWasTrackedEnemy)
	{
		return;
	}

	OnEnemyUnregistered.Broadcast(Enemy);

	if (AMA_AICharacterBase* AIChar = Cast<AMA_AICharacterBase>(Enemy))
	{
		if (AIChar->bIsBoss)
		{
			OnBossDefeated.Broadcast();
		}
	}

	if (CurrentRoomPhase != ERoomPhase::Fighting)
	{
		return;
	}

	OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());

	if (!ActiveEnemies.IsEmpty() || PendingEnemySpawnCount > 0)
	{
		return;
	}

	HandleWaveEnemiesDepleted();
}

TArray<AActor*> AMA_RunGameMode::GetActiveEnemies() const
{
	TArray<AActor*> Result;
	Result.Reserve(ActiveEnemies.Num());

	for (const TWeakObjectPtr<AActor>& EnemyPtr : ActiveEnemies)
	{
		if (AActor* Enemy = EnemyPtr.Get())
		{
			Result.Add(Enemy);
		}
	}

	return Result;
}

void AMA_RunGameMode::HandleWaveEnemiesDepleted()
{
	OnWaveEnded.Broadcast(CurrentWaveIndex, RoomWaves.Num());

	// 마지막 웨이브면 클리어, 아니면 다음 웨이브 준비
	const bool bIsLastWave = (CurrentWaveIndex >= RoomWaves.Num() - 1);
	if (bIsLastWave)
	{
		HandleRoomCleared();
		return;
	}

	const int32 NextWaveIndex = CurrentWaveIndex + 1;
	if (RoomWaves[NextWaveIndex].bRequiresTrigger)
	{
		bWaitingForTrigger = true;
		OnWaveReadyToTrigger.Broadcast(NextWaveIndex, RoomWaves.Num());
	}
	else
	{
		GetWorldTimerManager().SetTimer(
			WaveTimerHandle,
			this,
			&AMA_RunGameMode::StartNextWave,
			BetweenWaveDelay,
			false
		);
	}
}

// ─────────────────────────────────────────────────────────────
//  Room Lifecycle
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::NotifyRoomLoaded(AMA_RoomAnchor* RoomAnchor)
{
	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(RewardChoiceOpenTimerHandle);
	ClearPressureGhost();
	for (FTimerHandle& TimerHandle : EnemySpawnTimerHandles)
	{
		GetWorldTimerManager().ClearTimer(TimerHandle);
	}
	EnemySpawnTimerHandles.Reset();
	PendingEnemySpawnCount = 0;
	ActiveEnemies.Reset();
	SpawnedRewards.Reset();
	PendingLuckyTreasureChests.Reset();
	CloseRewardChoiceWidget();
	CurrentRewardChoices.Reset();
	RewardChoosingPlayer = nullptr;
	RoomWaves.Reset();
	CurrentWaveIndex = -1;
	CurrentRoomAnchor = RoomAnchor;
	CurrentRoomPhase = ERoomPhase::Idle;
	bExitPortalsUnlocked = false;
	bRoomRewardResolved = false;
	bPressureGhostEnabledForCurrentRoom = false;

	if (!IsValid(RoomAnchor))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameMode] NotifyRoomLoaded: RoomAnchor is null."));
		return;
	}

	const FRoomDefinition* RoomDef = FindCurrentRoomDefinition();
	if (!RoomDef)
	{
		HandleRoomCleared();
		return;
	}

	SpawnRoomNPCs(*RoomDef);

	if (RoomDef->Waves.IsEmpty())
	{
		HandleRoomCleared();
		return;
	}

	InitializeWaves(*RoomDef);
}

// ─────────────────────────────────────────────────────────────
//  Wave System
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::InitializeWaves(const FRoomDefinition& RoomDef)
{
	RoomWaves = RoomDef.Waves;
	CurrentWaveIndex = -1;
	bWaitingForTrigger = false;
	bPressureGhostEnabledForCurrentRoom = RoomDef.RoomType == ERoomType::Combat
		|| RoomDef.RoomType == ERoomType::Elite;

	const bool bFirstWaveRequiresTrigger = RoomWaves.Num() > 0 && RoomWaves[0].bRequiresTrigger;

	OnRoomFightStarted.Broadcast();

	// 첫 웨이브가 트리거 대기면 즉시 대기 상태로, 아니면 딜레이 후 자동 시작
	if (bFirstWaveRequiresTrigger)
	{
		bWaitingForTrigger = true;
		OnWaveReadyToTrigger.Broadcast(0, RoomWaves.Num());
	}
	else
	{
		if (FirstWaveDelay <= 0.f)
		{
			StartNextWave();
			return;
		}

		GetWorldTimerManager().SetTimer(
			WaveTimerHandle,
			this,
			&AMA_RunGameMode::StartNextWave,
			FirstWaveDelay,
			false
		);
	}
}

void AMA_RunGameMode::RequestNextWave()
{
	if (!bWaitingForTrigger)
	{
		return;
	}

	bWaitingForTrigger = false;
	StartNextWave();
}

void AMA_RunGameMode::StartNextWave()
{
	bWaitingForTrigger = false;

	while (true)
	{
		CurrentWaveIndex++;

		if (CurrentWaveIndex >= RoomWaves.Num())
		{
			HandleRoomCleared();
			return;
		}

		const FWaveDefinition& Wave = RoomWaves[CurrentWaveIndex];
		const int32 RemainingEnemyCount = SpawnWaveEnemies(Wave);
		PruneInvalidEnemies();

		if (RemainingEnemyCount > 0 || !ActiveEnemies.IsEmpty() || PendingEnemySpawnCount > 0)
		{
			break;
		}

		UE_LOG(LogTemp, Warning,
			TEXT("[Wave] Wave %d has no valid enemies, skipping."),
			CurrentWaveIndex
		);
	}

	CurrentRoomPhase = ERoomPhase::Fighting;
	StartPressureGhostTimerIfNeeded();
	OnWaveStarted.Broadcast(CurrentWaveIndex, RoomWaves.Num());
	OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());

	UE_LOG(LogTemp, Log,
		TEXT("[Wave] Wave %d/%d started | Enemies=%d"),
		CurrentWaveIndex + 1,
		RoomWaves.Num(),
		GetRemainingEnemyCount()
	);
}

int32 AMA_RunGameMode::SpawnWaveEnemies(const FWaveDefinition& Wave)
{
	EnemySpawnTimerHandles.Reset();
	PendingEnemySpawnCount = 0;

	if (!IsValid(CurrentRoomAnchor))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameMode] SpawnWaveEnemies: CurrentRoomAnchor가 NULL입니다. 적 스폰이 불가능합니다."));
		return 0;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return 0;
	}

	TArray<FEnemySpawnEntry> ValidEntries;
	for (const FEnemySpawnEntry& Entry : Wave.Enemies)
	{
		if (!Entry.EnemyClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnWaveEnemies: EnemyClass가 NULL인 항목이 있습니다. RoomDefinition의 Waves 데이터를 확인하세요."));
			continue;
		}

		ValidEntries.Add(Entry);
	}

	if (Wave.bRandomizeEnemySpawnOrder && ValidEntries.Num() > 1)
	{
		Algo::RandomShuffle(ValidEntries);
	}

	PendingEnemySpawnCount = ValidEntries.Num();
	if (PendingEnemySpawnCount <= 0)
	{
		return 0;
	}

	for (int32 Index = 0; Index < ValidEntries.Num(); ++Index)
	{
		const FEnemySpawnEntry Entry = ValidEntries[Index];
		const float Delay = EnemySpawnInterval * Index;
		if (Delay <= 0.f)
		{
			SpawnWaveEnemy(Entry);
			continue;
		}

		FTimerHandle& TimerHandle = EnemySpawnTimerHandles.AddDefaulted_GetRef();
		FTimerDelegate SpawnDelegate;
		SpawnDelegate.BindUObject(this, &AMA_RunGameMode::SpawnWaveEnemy, Entry);
		World->GetTimerManager().SetTimer(TimerHandle, SpawnDelegate, Delay, false);
	}

	return GetRemainingEnemyCount();
}

void AMA_RunGameMode::SpawnWaveEnemy(FEnemySpawnEntry Entry)
{
	PendingEnemySpawnCount = FMath::Max(0, PendingEnemySpawnCount - 1);

	if (!IsValid(CurrentRoomAnchor))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameMode] SpawnWaveEnemy: CurrentRoomAnchor가 NULL입니다. 적 스폰이 불가능합니다."));
		if (CurrentRoomPhase == ERoomPhase::Fighting)
		{
			OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());
			if (ActiveEnemies.IsEmpty() && PendingEnemySpawnCount <= 0)
			{
				HandleWaveEnemiesDepleted();
			}
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		if (CurrentRoomPhase == ERoomPhase::Fighting)
		{
			OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());
			if (ActiveEnemies.IsEmpty() && PendingEnemySpawnCount <= 0)
			{
				HandleWaveEnemiesDepleted();
			}
		}
		return;
	}

	if (!Entry.EnemyClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnWaveEnemy: EnemyClass가 NULL인 항목이 있습니다. RoomDefinition의 Waves 데이터를 확인하세요."));
		if (CurrentRoomPhase == ERoomPhase::Fighting)
		{
			OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());
			if (ActiveEnemies.IsEmpty() && PendingEnemySpawnCount <= 0)
			{
				HandleWaveEnemiesDepleted();
			}
		}
		return;
	}

	const FTransform SpawnTransform = CurrentRoomAnchor->GetRandomEnemySpawnTransform(
		UGameplayStatics::GetPlayerCharacter(this, 0),
		EnemySpawnMinDistanceFromPlayer,
		EnemySpawnMaxDistanceFromPlayer);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* SpawnedEnemy = World->SpawnActor<AActor>(
		Entry.EnemyClass, SpawnTransform, SpawnParams);

	if (!IsValid(SpawnedEnemy))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameMode] SpawnWaveEnemy: %s 스폰 실패 — 위치: %s"),
			*Entry.EnemyClass->GetName(), *SpawnTransform.GetLocation().ToString());
	}
	else
	{
		if (AMA_AICharacterBase* SpawnedAI = Cast<AMA_AICharacterBase>(SpawnedEnemy))
		{
			ApplyCurseEnhancementIfRolled(SpawnedAI);
		}
		RegisterEnemy(SpawnedEnemy);
	}

	if (CurrentRoomPhase == ERoomPhase::Fighting)
	{
		OnEnemyCountChanged.Broadcast(GetRemainingEnemyCount());

		if (ActiveEnemies.IsEmpty() && PendingEnemySpawnCount <= 0)
		{
			HandleWaveEnemiesDepleted();
		}
	}
}

void AMA_RunGameMode::ApplyCurseEnhancementIfRolled(AMA_AICharacterBase* SpawnedAI) const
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

void AMA_RunGameMode::SpawnRoomNPCs(const FRoomDefinition& RoomDef)
{
	if (RoomDef.NPCSpawns.IsEmpty())
	{
		UE_LOG(LogTemp, Log, TEXT("[GameMode][NPCSpawn] RoomID='%s' has no NPCSpawns."),
			*RoomDef.RoomID.ToString());
		return;
	}

	if (!IsValid(CurrentRoomAnchor))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameMode] SpawnRoomNPCs: CurrentRoomAnchor가 NULL입니다. NPC 스폰이 불가능합니다."));
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[GameMode][NPCSpawn] RoomID='%s' | NPCSpawnCount=%d | Anchor=%s"),
		*RoomDef.RoomID.ToString(),
		RoomDef.NPCSpawns.Num(),
		*CurrentRoomAnchor->GetName());

	for (const FNPCSpawnEntry& Entry : RoomDef.NPCSpawns)
	{
		if (!Entry.NPCClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnRoomNPCs: NPCClass가 NULL인 항목이 있습니다. RoomDefinition의 NPCSpawns 데이터를 확인하세요."));
			continue;
		}

		const FTransform SpawnTransform =
			CurrentRoomAnchor->GetNPCSpawnTransformByTag(Entry.SpawnPointTag);

		UE_LOG(LogTemp, Log, TEXT("[GameMode][NPCSpawn] Request | RoomID='%s' | NPCClass=%s | SpawnPointTag='%s' | RequestedLocation=%s | RequestedRotation=%s"),
			*RoomDef.RoomID.ToString(),
			*Entry.NPCClass->GetName(),
			*Entry.SpawnPointTag.ToString(),
			*SpawnTransform.GetLocation().ToString(),
			*SpawnTransform.GetRotation().Rotator().ToString());

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AMA_BaseNPC* SpawnedNPC = World->SpawnActor<AMA_BaseNPC>(
			Entry.NPCClass, SpawnTransform, SpawnParams);

		if (!IsValid(SpawnedNPC))
		{
			UE_LOG(LogTemp, Error, TEXT("[GameMode] SpawnRoomNPCs: %s 스폰 실패 — 위치: %s"),
				*Entry.NPCClass->GetName(), *SpawnTransform.GetLocation().ToString());
			continue;
		}

		UE_LOG(LogTemp, Log, TEXT("[GameMode][NPCSpawn] Spawned | NPC=%s | Class=%s | ActualLocation=%s | ActualRotation=%s | RequestedLocation=%s"),
			*SpawnedNPC->GetName(),
			*SpawnedNPC->GetClass()->GetName(),
			*SpawnedNPC->GetActorLocation().ToString(),
			*SpawnedNPC->GetActorRotation().ToString(),
			*SpawnTransform.GetLocation().ToString());
	}
}

void AMA_RunGameMode::StartPressureGhostTimerIfNeeded()
{
	if (!bPressureGhostEnabledForCurrentRoom
		|| !PressureGhostClass
		|| GetWorldTimerManager().IsTimerActive(PressureGhostTimerHandle))
	{
		return;
	}

	if (PressureGhostSpawnDelay <= 0.f)
	{
		SpawnPressureGhost();
		return;
	}

	GetWorldTimerManager().SetTimer(
		PressureGhostTimerHandle,
		this,
		&AMA_RunGameMode::SpawnPressureGhost,
		PressureGhostSpawnDelay,
		true
	);
}

void AMA_RunGameMode::SpawnPressureGhost()
{
	if (!bPressureGhostEnabledForCurrentRoom
		|| CurrentRoomPhase != ERoomPhase::Fighting
		|| !PressureGhostClass)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!IsValid(PlayerCharacter))
	{
		return;
	}

	const float Angle = FMath::FRandRange(0.f, 2.f * PI);
	const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
	const FVector SpawnLocation = PlayerCharacter->GetActorLocation() + Direction * PressureGhostSpawnDistance;
	const FRotator SpawnRotation = (PlayerCharacter->GetActorLocation() - SpawnLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_RoomPressureGhost* SpawnedPressureGhost = World->SpawnActor<AMA_RoomPressureGhost>(
		PressureGhostClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (!IsValid(SpawnedPressureGhost))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnPressureGhost: PressureGhost 스폰에 실패했습니다."));
		return;
	}

	SpawnedPressureGhosts.RemoveAll([](const TObjectPtr<AMA_RoomPressureGhost>& Ghost)
	{
		return !IsValid(Ghost);
	});
	SpawnedPressureGhosts.Add(SpawnedPressureGhost);

	if (AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(PlayerCharacter))
	{
		if (!PressureGhostSpawnMessage.IsEmpty())
		{
			Player->ShowPlayerMessage(PressureGhostSpawnMessage, PressureGhostSpawnMessageColor);
		}
	}
}

void AMA_RunGameMode::ClearPressureGhost()
{
	GetWorldTimerManager().ClearTimer(PressureGhostTimerHandle);

	for (AMA_RoomPressureGhost* PressureGhost : SpawnedPressureGhosts)
	{
		if (IsValid(PressureGhost))
		{
			PressureGhost->Destroy();
		}
	}

	SpawnedPressureGhosts.Empty();
}

void AMA_RunGameMode::ShowPlayerMessage(const FText& Message, const FLinearColor& Color) const
{
	if (Message.IsEmpty())
	{
		return;
	}

	AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player))
	{
		return;
	}

	Player->ShowPlayerMessage(Message, Color);
}

// ─────────────────────────────────────────────────────────────
//  Room Clear / Reward
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::HandleRoomCleared()
{
	ClearPressureGhost();

	CurrentRoomPhase = ERoomPhase::Cleared;
	OnRoomCleared.Broadcast();
	CleanupRoomClearActors();
	DiscoverLuckyTreasureChests();

	int32 ClearedRoomDepth = 0;
	ERoomType ClearedRoomType = ERoomType::Error;
	FName ClearedRoomID = NAME_None;
	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (const FRoomDefinition* RoomDef = FindCurrentRoomDefinition())
		{
			ClearedRoomType = RoomDef->RoomType;
			ClearedRoomID = RoomDef->RoomID;
		}

		if (UMA_RunSubsystem* RS = GI->GetSubsystem<UMA_RunSubsystem>())
		{
			ClearedRoomDepth = RS->GetRunState().CurrentDepth;
			RS->AddCurseForRoomType(ClearedRoomType);
			RS->MarkCurrentMapNodeCleared();
			RS->NotifyRoomCleared();
		}
	}

	if (ClearedRoomType == ERoomType::Gem)
	{
		GrantGemRoomReward(ClearedRoomDepth);
	}

	SpawnReward(ClearedRoomDepth, ClearedRoomType, ClearedRoomID);
}

void AMA_RunGameMode::GrantGemRoomReward(int32 RewardDepth) const
{
	UGameInstance* GI = GetGameInstance();
	UMA_RunSubsystem* RunSubsystem = GI ? GI->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	UMA_PlayerProgressSubsystem* ProgressSubsystem = GI ? GI->GetSubsystem<UMA_PlayerProgressSubsystem>() : nullptr;
	if (!RunSubsystem || !ProgressSubsystem)
	{
		return;
	}

	const int32 GemAmount = RunSubsystem->GetGemRewardAmountForDepth(RewardDepth);
	if (GemAmount <= 0)
	{
		return;
	}

	ProgressSubsystem->AddGems(GemAmount);
}

void AMA_RunGameMode::CleanupRoomClearActors() const
{
	TSet<TObjectPtr<ULevel>> CleanedLevels;

	auto CleanupLevel = [&CleanedLevels](ULevel* Level)
	{
		if (!IsValid(Level) || CleanedLevels.Contains(Level))
		{
			return;
		}

		CleanedLevels.Add(Level);

		TArray<TWeakObjectPtr<AActor>> CleanupTargets;
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor))
			{
				continue;
			}

			if (Actor->GetClass()->ImplementsInterface(UMA_RoomClearCleanupInterface::StaticClass()))
			{
				CleanupTargets.Add(Actor);
			}
		}

		for (const TWeakObjectPtr<AActor>& ActorPtr : CleanupTargets)
		{
			AActor* Actor = ActorPtr.Get();
			if (IsValid(Actor))
			{
				IMA_RoomClearCleanupInterface::Execute_HandleRoomClearCleanup(Actor);
			}
		}
	};

	if (IsValid(CurrentRoomAnchor))
	{
		CleanupLevel(CurrentRoomAnchor->GetLevel());
	}

	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		CleanupLevel(World->PersistentLevel);
	}
}

void AMA_RunGameMode::SpawnReward(int32 RewardDepth, ERoomType RewardRoomType, FName /*RewardRoomID*/)
{
	if (!IsValid(CurrentRoomAnchor))
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	const bool bShouldOfferRoomClearReward =
		RewardRoomType == ERoomType::Combat ||
		RewardRoomType == ERoomType::Elite ||
		RewardRoomType == ERoomType::Boss;
	if (!bShouldOfferRoomClearReward)
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	const UMA_RewardRarityWeightData* RarityWeightData = ResolveRewardRarityWeightData();
	if (!RarityWeightData)
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	TArray<FRarityWeightEntry> RewardRarityWeights;
	if (!RarityWeightData->GetRarityWeightsForDepthAndRoomType(RewardDepth, RewardRoomType, RewardRarityWeights))
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	float TotalRewardRarityWeight = 0.f;
	for (const FRarityWeightEntry& Entry : RewardRarityWeights)
	{
		if (Entry.Weight > 0.f)
		{
			TotalRewardRarityWeight += Entry.Weight;
		}
	}

	if (TotalRewardRarityWeight <= 0.f)
	{
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnReward: 플레이어를 찾을 수 없어 보상 선택을 건너뜁니다."));
		CompleteRoomRewardAndTryUnlockExitPortals();
		return;
	}

	CurrentRewardChoices.Reset();
	if (!BuildRewardChoices(Player, RewardDepth, RewardRoomType, CurrentRewardChoices))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] SpawnReward: 선택 가능한 보상이 없어 보상 단계를 완료합니다."));
		CompleteRewardChoice();
		return;
	}

	RewardChoosingPlayer = Player;
	if (RewardChoiceOpenDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			RewardChoiceOpenTimerHandle,
			this,
			&AMA_RunGameMode::OpenPendingRewardChoiceWidget,
			RewardChoiceOpenDelay,
			false
		);
		return;
	}

	OpenPendingRewardChoiceWidget();
}

bool AMA_RunGameMode::BuildRewardChoices(AMA_CharacterBase* Player, int32 RewardDepth, ERoomType RewardRoomType,
	TArray<FMA_RewardChoiceEntry>& OutChoices)
{
	OutChoices.Reset();

	if (!IsValid(Player))
	{
		return false;
	}

	const int32 TargetChoiceCount = FMath::Clamp(RewardChoiceCount, 1, 3);
	const int32 AttemptsPerSlot = FMath::Max(RewardChoiceGenerationAttemptsPerSlot, 1);
	TSet<TSoftClassPtr<AMA_RoomRewardActor>> PickedThisChoice;
	FGameplayTag RewardThemeToken;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
		{
			RewardThemeToken = RunSubsystem->GetRunState().CurrentRewardThemeToken;
		}
	}
	bool bThemeRewardFallbackLogged = false;

	for (int32 ChoiceIndex = 0; ChoiceIndex < TargetChoiceCount; ++ChoiceIndex)
	{
		for (int32 Attempt = 0; Attempt < AttemptsPerSlot; ++Attempt)
		{
			const EMA_RewardRarity RolledRarity = PickRewardRarity(RewardDepth, RewardRoomType);
			if (RolledRarity == EMA_RewardRarity::None)
			{
				return false;
			}

			FMA_ResolvedReward Reward;
			const bool bResolvedThemeReward = RewardThemeToken.IsValid()
				&& UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerWithSetTokenExcludingPicked(
					Player,
					RolledRarity,
					RewardThemeToken,
					Reward,
					&PickedThisChoice);

			const bool bResolvedFallbackReward = !bResolvedThemeReward
				&& UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerExcludingPicked(Player, RolledRarity, Reward, &PickedThisChoice);

			if (RewardThemeToken.IsValid() && !bResolvedThemeReward && bResolvedFallbackReward && !bThemeRewardFallbackLogged)
			{
				bThemeRewardFallbackLogged = true;
				UE_LOG(LogTemp, Warning, TEXT("[RewardTheme] Token '%s'에 맞는 보상 후보가 부족해 기존 랜덤 보상으로 fallback합니다. RewardItemPool/RewardActor SetTokens를 확인하세요."),
					*RewardThemeToken.ToString());
			}

			if (bResolvedThemeReward || bResolvedFallbackReward)
			{
				FMA_RewardChoiceEntry Entry;
				Entry.Reward = Reward;
				OutChoices.Add(Entry);
				break;
			}
		}
	}

	return !OutChoices.IsEmpty();
}

EMA_RewardRarity AMA_RunGameMode::PickRewardRarity(int32 RewardDepth, ERoomType RewardRoomType)
{
	const UMA_RewardRarityWeightData* WeightData = ResolveRewardRarityWeightData();
	if (!WeightData)
	{
		return EMA_RewardRarity::None;
	}

	return WeightData->PickRarityForDepthAndRoomType(RewardDepth, RewardRoomType);
}

UMA_RewardRarityWeightData* AMA_RunGameMode::ResolveRewardRarityWeightData()
{
	if (CachedRewardRarityWeightData)
	{
		return CachedRewardRarityWeightData;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	CachedRewardRarityWeightData = Settings ? Settings->RewardRarityWeightData.LoadSynchronous() : nullptr;
	return CachedRewardRarityWeightData;
}

TSubclassOf<UMA_RewardChoiceWidget> AMA_RunGameMode::ResolveRewardChoiceWidgetClass()
{
	if (CachedRewardChoiceWidgetClass)
	{
		return CachedRewardChoiceWidgetClass;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	CachedRewardChoiceWidgetClass = Settings ? Settings->RewardChoiceWidgetClass.LoadSynchronous() : nullptr;
	return CachedRewardChoiceWidgetClass;
}

void AMA_RunGameMode::OpenPendingRewardChoiceWidget()
{
	GetWorldTimerManager().ClearTimer(RewardChoiceOpenTimerHandle);

	if (CurrentRoomPhase != ERoomPhase::Cleared)
	{
		return;
	}

	AMA_CharacterBase* Player = RewardChoosingPlayer.Get();
	if (!IsValid(Player) || CurrentRewardChoices.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] OpenPendingRewardChoiceWidget: 보상 선택 정보를 찾을 수 없어 보상 단계를 완료합니다."));
		CompleteRewardChoice();
		return;
	}

	if (!OpenRewardChoiceWidget(Player, CurrentRewardChoices))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] OpenPendingRewardChoiceWidget: 보상 선택 UI를 열 수 없어 보상 단계를 완료합니다."));
		CompleteRewardChoice();
		return;
	}

	ShowPlayerMessage(RewardAvailableMessage, RewardAvailableMessageColor);
}

bool AMA_RunGameMode::OpenRewardChoiceWidget(AMA_CharacterBase* Player, const TArray<FMA_RewardChoiceEntry>& Choices)
{
	APlayerController* PC = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
	if (!PC)
	{
		return false;
	}

	TSubclassOf<UMA_RewardChoiceWidget> WidgetClass = ResolveRewardChoiceWidgetClass();
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardChoice] RewardChoiceWidgetClass가 설정되지 않았습니다."));
		return false;
	}

	CloseRewardChoiceWidget();

	ActiveRewardChoiceWidget = CreateWidget<UMA_RewardChoiceWidget>(PC, WidgetClass);
	if (!ActiveRewardChoiceWidget)
	{
		return false;
	}

	ActiveRewardChoiceWidget->InitializeRewardChoices(Player, Choices);
	ActiveRewardChoiceWidget->OnRewardChoiceSelected.RemoveDynamic(this, &AMA_RunGameMode::HandleRewardChoiceSelected);
	ActiveRewardChoiceWidget->OnRewardChoiceSelected.AddDynamic(this, &AMA_RunGameMode::HandleRewardChoiceSelected);
	ActiveRewardChoiceWidget->AddToViewport(100);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveRewardChoiceWidget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
	PC->FlushPressedKeys();

	return true;
}

void AMA_RunGameMode::CloseRewardChoiceWidget()
{
	if (ActiveRewardChoiceWidget)
	{
		ActiveRewardChoiceWidget->OnRewardChoiceSelected.RemoveDynamic(this, &AMA_RunGameMode::HandleRewardChoiceSelected);
		ActiveRewardChoiceWidget->RemoveFromParent();
		ActiveRewardChoiceWidget = nullptr;
	}

	if (RewardChoosingPlayer)
	{
		if (APlayerController* PC = Cast<APlayerController>(RewardChoosingPlayer->GetController()))
		{
			if (AMA_PlayerControllerBase* MAPlayerController = Cast<AMA_PlayerControllerBase>(PC))
			{
				MAPlayerController->ApplyDefaultInputMode();
			}
			else
			{
				PC->SetShowMouseCursor(true);
				FInputModeGameAndUI InputMode;
				InputMode.SetHideCursorDuringCapture(false);
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
				PC->SetInputMode(InputMode);
			}
			PC->FlushPressedKeys();
		}
	}
}

bool AMA_RunGameMode::ShouldOpenActiveSkillReplacement(AMA_CharacterBase* Player, const FMA_ResolvedReward& Reward) const
{
	if (!IsValid(Player) || Reward.RewardInfo.RewardType != EMA_RewardItemType::Active || !Reward.ActiveSkillClass)
	{
		return false;
	}

	const UMA_ActiveSkillComponent* ActiveSkillComponent = Player->GetMAActiveSkillComponent();
	if (!ActiveSkillComponent || ActiveSkillComponent->HasSkill(Reward.ActiveSkillClass))
	{
		return false;
	}

	return ActiveSkillComponent->FindFirstEmptySlot() == INDEX_NONE;
}

bool AMA_RunGameMode::OpenActiveSkillReplacementForRewardChoice(AMA_CharacterBase* Player, int32 ChoiceIndex)
{
	if (!CurrentRewardChoices.IsValidIndex(ChoiceIndex))
	{
		return false;
	}

	AMA_PlayerControllerBase* PC = Player ? Cast<AMA_PlayerControllerBase>(Player->GetController()) : nullptr;
	if (!PC)
	{
		return false;
	}

	const FMA_ResolvedReward& Reward = CurrentRewardChoices[ChoiceIndex].Reward;
	PendingActiveSkillReplacementChoiceIndex = ChoiceIndex;

	CloseRewardChoiceWidget();

	FMAActiveSkillReplacementFinished CompletionDelegate;
	CompletionDelegate.BindUObject(this, &AMA_RunGameMode::HandleActiveSkillReplacementRewardChoiceFinished);
	if (!PC->OpenActiveSkillReplacementWidget(Player, Reward.ActiveSkillClass, Reward.RewardInfo, 1, CompletionDelegate))
	{
		PendingActiveSkillReplacementChoiceIndex = INDEX_NONE;
		OpenRewardChoiceWidget(Player, CurrentRewardChoices);
		return false;
	}

	return true;
}

void AMA_RunGameMode::HandleActiveSkillReplacementRewardChoiceFinished(
	bool bAccepted,
	int32 SlotIndex,
	TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass,
	int32 ReplacedSkillLevel)
{
	const int32 ChoiceIndex = PendingActiveSkillReplacementChoiceIndex;
	PendingActiveSkillReplacementChoiceIndex = INDEX_NONE;

	if (CurrentRoomPhase != ERoomPhase::Cleared || !CurrentRewardChoices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	AMA_CharacterBase* Player = RewardChoosingPlayer.Get();
	if (!IsValid(Player))
	{
		return;
	}

	if (!bAccepted)
	{
		const FMA_ResolvedReward& Reward = CurrentRewardChoices[ChoiceIndex].Reward;
		AMA_ActiveSkillRoomRewardActor::SpawnActiveSkillRewardNearCharacter(Player, Reward.ActiveSkillClass, Reward.RewardInfo, 1);
		CompleteRewardChoice();
		return;
	}

	const FMA_ResolvedReward& Reward = CurrentRewardChoices[ChoiceIndex].Reward;
	if (ReplacedSkillClass)
	{
		AMA_ActiveSkillRoomRewardActor::SpawnActiveSkillRewardNearCharacter(Player, ReplacedSkillClass, FMA_RewardItemInfo(), ReplacedSkillLevel);
	}

	FMA_RewardItemInfo GrantedInfo;
	if (!UMA_EffectFunctionLibrary::FinalizeResolvedRewardToPlayer(Player, Reward, GrantedInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardChoice] ActiveSkill replacement reward finalize failed: %s"), *GetNameSafe(Reward.RewardClass));
		OpenRewardChoiceWidget(Player, CurrentRewardChoices);
		return;
	}

	CompleteRewardChoice();
}

void AMA_RunGameMode::HandleRewardChoiceSelected(int32 ChoiceIndex)
{
	if (CurrentRoomPhase != ERoomPhase::Cleared || !CurrentRewardChoices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	AMA_CharacterBase* Player = RewardChoosingPlayer.Get();
	if (!IsValid(Player))
	{
		return;
	}

	const FMA_ResolvedReward& Reward = CurrentRewardChoices[ChoiceIndex].Reward;
	if (!Reward.IsValid())
	{
		return;
	}

	if (ShouldOpenActiveSkillReplacement(Player, Reward))
	{
		if (!OpenActiveSkillReplacementForRewardChoice(Player, ChoiceIndex))
		{
			UE_LOG(LogTemp, Warning, TEXT("[RewardChoice] ActiveSkill 교체 UI를 열 수 없습니다: %s"), *GetNameSafe(Reward.RewardClass));
		}
		return;
	}

	FMA_RewardItemInfo GrantedInfo;
	if (!UMA_EffectFunctionLibrary::GrantResolvedRewardToPlayer(Player, Reward, GrantedInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardChoice] 보상 지급 실패: %s"), *GetNameSafe(Reward.RewardClass));
		return;
	}

	CloseRewardChoiceWidget();
	CompleteRewardChoice();
}

void AMA_RunGameMode::CompleteRewardChoice()
{
	if (CurrentRoomPhase != ERoomPhase::Cleared)
	{
		return;
	}

	CompleteRoomRewardAndTryUnlockExitPortals();
}

void AMA_RunGameMode::NotifyRewardCollected(AMA_RoomRewardActor* CollectedReward)
{
	if (CurrentRoomPhase != ERoomPhase::Cleared)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(RewardChoiceOpenTimerHandle);
	CurrentRoomPhase = ERoomPhase::Rewarding;

	// 수령하지 않은 나머지 보상 제거
	for (TObjectPtr<AMA_RoomRewardActor>& Reward : SpawnedRewards)
	{
		if (IsValid(Reward) && Reward != CollectedReward)
		{
			Reward->ExpireReward();
		}
	}
	SpawnedRewards.Reset();

	CompleteRoomRewardAndTryUnlockExitPortals();
}

void AMA_RunGameMode::RegisterLuckyTreasureChest(AMA_LuckyTreasureChestActor* Chest)
{
	if (!IsValid(Chest))
	{
		return;
	}

	if (bExitPortalsUnlocked || CurrentRoomPhase == ERoomPhase::Transitioning)
	{
		Chest->SetInteractionEnabled(false);
		return;
	}

	PendingLuckyTreasureChests.AddUnique(TWeakObjectPtr<AMA_LuckyTreasureChestActor>(Chest));
	Chest->SetInteractionEnabled(bRoomRewardResolved);
}

void AMA_RunGameMode::NotifyLuckyTreasureChestResolved(AMA_LuckyTreasureChestActor* Chest)
{
	PendingLuckyTreasureChests.RemoveAll([Chest](const TWeakObjectPtr<AMA_LuckyTreasureChestActor>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Chest;
	});

	TryUnlockExitPortalsAfterObjectives();
}

void AMA_RunGameMode::CompleteRoomRewardAndTryUnlockExitPortals()
{
	if (bRoomRewardResolved)
	{
		TryUnlockExitPortalsAfterObjectives();
		return;
	}

	GetWorldTimerManager().ClearTimer(RewardChoiceOpenTimerHandle);
	CurrentRoomPhase = ERoomPhase::Rewarding;
	CurrentRewardChoices.Reset();
	RewardChoosingPlayer = nullptr;
	bRoomRewardResolved = true;

	OnRewardCollected.Broadcast();
	EnablePendingLuckyTreasureChests();
	TryUnlockExitPortalsAfterObjectives();
}

void AMA_RunGameMode::DiscoverLuckyTreasureChests()
{
	TSet<TObjectPtr<ULevel>> VisitedLevels;

	auto VisitLevel = [this, &VisitedLevels](ULevel* Level)
	{
		if (!IsValid(Level) || VisitedLevels.Contains(Level))
		{
			return;
		}

		VisitedLevels.Add(Level);
		for (AActor* Actor : Level->Actors)
		{
			if (AMA_LuckyTreasureChestActor* Chest = Cast<AMA_LuckyTreasureChestActor>(Actor))
			{
				RegisterLuckyTreasureChest(Chest);
			}
		}
	};

	if (IsValid(CurrentRoomAnchor))
	{
		VisitLevel(CurrentRoomAnchor->GetLevel());
	}

	if (UWorld* World = GetWorld())
	{
		VisitLevel(World->PersistentLevel);
	}
}

void AMA_RunGameMode::PruneLuckyTreasureChests()
{
	PendingLuckyTreasureChests.RemoveAll([](const TWeakObjectPtr<AMA_LuckyTreasureChestActor>& Ptr)
	{
		return !Ptr.IsValid() || Ptr->IsResolved();
	});
}

void AMA_RunGameMode::EnablePendingLuckyTreasureChests()
{
	PruneLuckyTreasureChests();

	for (const TWeakObjectPtr<AMA_LuckyTreasureChestActor>& ChestPtr : PendingLuckyTreasureChests)
	{
		if (AMA_LuckyTreasureChestActor* Chest = ChestPtr.Get())
		{
			Chest->SetInteractionEnabled(true);
		}
	}
}

void AMA_RunGameMode::TryUnlockExitPortalsAfterObjectives()
{
	if (!bRoomRewardResolved || bExitPortalsUnlocked || CurrentRoomPhase == ERoomPhase::Transitioning)
	{
		return;
	}

	PruneLuckyTreasureChests();
	if (!PendingLuckyTreasureChests.IsEmpty())
	{
		return;
	}

	UnlockExitPortals();
}

void AMA_RunGameMode::UnlockExitPortals()
{
	if (!IsValid(CurrentRoomAnchor))
	{
		return;
	}

	if (bExitPortalsUnlocked)
	{
		return;
	}

	bExitPortalsUnlocked = true;
	ShowPlayerMessage(NextRoomAvailableMessage, NextRoomAvailableMessageColor);

	// GetAllActorsOfClass는 스트리밍 레벨 액터를 NotifyRoomLoaded 시점에
	// 아직 찾지 못하는 경우가 있다.
	// RoomAnchor와 같은 레벨의 액터를 직접 순회하는 방식으로 통일한다.
	ULevel* RoomLevel = CurrentRoomAnchor->GetLevel();
	if (!IsValid(RoomLevel))
	{
		OnExitPortalsUnlocked.Broadcast();
		return;
	}

	// RoomAnchor에 명시된 배열 순서를 우선 사용한다. 비어 있으면 레벨 배치 포탈을 자동 수집한다.
	TArray<AMA_RoomChoicePortal*> ChoicePortals = CurrentRoomAnchor->GetExitChoicePortalsOrdered();
	if (ChoicePortals.IsEmpty())
	{
		for (AActor* Actor : RoomLevel->Actors)
		{
			if (AMA_RoomChoicePortal* Portal = Cast<AMA_RoomChoicePortal>(Actor))
			{
				ChoicePortals.Add(Portal);
			}
		}

		const FVector AnchorLocation = CurrentRoomAnchor->GetActorLocation();
		const FVector AnchorRight = CurrentRoomAnchor->GetActorRightVector();
		ChoicePortals.Sort([AnchorLocation, AnchorRight](const AMA_RoomChoicePortal& A, const AMA_RoomChoicePortal& B)
		{
			const float DotA = FVector::DotProduct(A.GetActorLocation() - AnchorLocation, AnchorRight);
			const float DotB = FVector::DotProduct(B.GetActorLocation() - AnchorLocation, AnchorRight);
			if (!FMath::IsNearlyEqual(DotA, DotB))
			{
				return DotA < DotB;
			}
			return A.GetName() < B.GetName();
		});
	}

	if (ChoicePortals.IsEmpty())
	{
		// 선택 포탈이 없는 기존 방은 베이스 ExitPortal을 열어 RunMap fallback을 유지한다.
		TArray<AMA_RoomExitPortal*> FallbackPortals;
		for (AActor* Actor : RoomLevel->Actors)
		{
			if (AMA_RoomExitPortal* Portal = Cast<AMA_RoomExitPortal>(Actor))
			{
				FallbackPortals.Add(Portal);
			}
		}

		for (AMA_RoomExitPortal* Portal : FallbackPortals)
		{
			if (IsValid(Portal))
			{
				Portal->Unlock();
			}
		}
		OnExitPortalsUnlocked.Broadcast();
		return;
	}

	for (AMA_RoomChoicePortal* Portal : ChoicePortals)
	{
		if (IsValid(Portal))
		{
			Portal->ClearExitOffer();
		}
	}

	UGameInstance* GI = GetGameInstance();
	UMA_RunSubsystem* RunSubsystem = GI ? GI->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	TArray<FMA_RoomExitOffer> Offers;
	if (RunSubsystem && RunSubsystem->GenerateNextRoomExitOffers(ChoicePortals.Num(), Offers))
	{
		const int32 AssignCount = FMath::Min(ChoicePortals.Num(), Offers.Num());
		for (int32 Index = 0; Index < AssignCount; ++Index)
		{
			AMA_RoomChoicePortal* Portal = ChoicePortals[Index];
			if (!IsValid(Portal))
			{
				continue;
			}

			Portal->AssignExitOffer(Offers[Index]);
			Portal->Unlock();
		}
	}
	else
	{
		// 설정/후보 누락 시 기존 RunMap 전환 포탈로 fallback한다.
		for (AMA_RoomChoicePortal* Portal : ChoicePortals)
		{
			if (IsValid(Portal))
			{
				Portal->Unlock();
			}
		}
	}

	OnExitPortalsUnlocked.Broadcast();
}

// ─────────────────────────────────────────────────────────────
//  Transition Notifications
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::NotifyTransitionStarted(FName NextLevelName)
{
	ClearPressureGhost();
	GetWorldTimerManager().ClearTimer(RewardChoiceOpenTimerHandle);
	CurrentRoomPhase = ERoomPhase::Transitioning;
	bExitPortalsUnlocked = false;
	OnRoomTransitionStarted.Broadcast(NextLevelName);
}

void AMA_RunGameMode::NotifyTransitionFinished(FName LoadedLevelName)
{
	OnRoomTransitionFinished.Broadcast(LoadedLevelName);
}

// ─────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────

void AMA_RunGameMode::PruneInvalidEnemies()
{
	ActiveEnemies.RemoveAll([](const TWeakObjectPtr<AActor>& Ptr)
	{
		return !Ptr.IsValid();
	});
}

const FRoomDefinition* AMA_RunGameMode::FindCurrentRoomDefinition() const
{
	const UGameInstance* GI = GetWorld()->GetGameInstance();
	if (!IsValid(GI))
	{
		return nullptr;
	}

	UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!IsValid(RunSubsystem))
	{
		return nullptr;
	}

	const UMA_RoomPoolData* RoomPoolData = RunSubsystem->GetRoomPoolData();
	if (!IsValid(RoomPoolData))
	{
		return nullptr;
	}

	const FName CurrentRoomID = RunSubsystem->GetRunState().CurrentRoomID;
	for (const FRoomDefinition& Room : RoomPoolData->Rooms)
	{
		if (Room.RoomID == CurrentRoomID)
		{
			return &Room;
		}
	}

	return nullptr;
}
