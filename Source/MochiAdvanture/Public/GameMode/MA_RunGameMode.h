#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Contents/MA_RewardChoiceTypes.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RunGameMode.generated.h"

struct FRoomDefinition;
class AMA_AICharacterBase;
class AMA_BaseNPC;
class AMA_RoomAnchor;
class AMA_LuckyTreasureChestActor;
class AMA_RoomPressureGhost;
class AMA_RoomRewardActor;
class AMA_RoomExitPortal;
class AMA_CharacterBase;
class UMA_RunSubsystem;
class UMA_RoomStreamingSubsystem;
class UMA_ElementVisualData;
class UMA_RarityColorData;
class UMA_RewardItemPoolData;
class UMA_RewardRarityWeightData;
class UMA_RewardTokenPayloadDataAsset;
class UMA_SetEffectDataAsset;
class UMA_ActiveSkill;
class UMA_RewardChoiceWidget;

/** 현재 방의 진행 단계. */
UENUM(BlueprintType)
enum class ERoomPhase : uint8
{
	Idle,          // 방 로드 직후, 전투 시작 전
	Fighting,      // 웨이브 진행 중
	Cleared,       // 모든 웨이브 클리어, 보상 대기 중
	Rewarding,     // 보상 수령 후, 보물상자 등 후처리 목표 진행 중
	Transitioning  // 다음 방으로 전환 중
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWaveStarted,        int32, WaveIndex,        int32, TotalWaves);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWaveEnded,          int32, WaveIndex,        int32, TotalWaves);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWaveReadyToTrigger, int32, PendingWaveIndex, int32, TotalWaves);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRoomFightStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossSpawned,         AMA_AICharacterBase*, Boss);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDefeated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyCountChanged,   int32, RemainingCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyRegistered,     AActor*, Enemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyUnregistered,   AActor*, Enemy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRoomCleared);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRewardCollected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnExitPortalsUnlocked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomTransitionStarted,  FName, NextLevelName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomTransitionFinished, FName, LoadedLevelName);

UCLASS()
class MOCHIADVANTURE_API AMA_RunGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMA_RunGameMode();

	/** 적을 ActiveEnemies에 등록. bIsBoss면 OnBossSpawned 브로드캐스트. */
	UFUNCTION(BlueprintCallable, Category = "Run|Combat")
	void RegisterEnemy(AActor* Enemy);

	/**
	 * 적 사망 시 호출. ActiveEnemies에서 제거 후 잔존 수 확인.
	 * 마지막 적이면 마지막 웨이브 여부에 따라 클리어 또는 다음 웨이브 진행.
	 */
	UFUNCTION(BlueprintCallable, Category = "Run|Combat")
	void NotifyEnemyDied(AActor* Enemy);

	/** RoomStreamingSubsystem이 레벨 로드 완료 후 호출. 웨이브 초기화 또는 즉시 클리어 분기. */
	void NotifyRoomLoaded(AMA_RoomAnchor* RoomAnchor);

	void NotifyTransitionStarted(FName NextLevelName);
	void NotifyTransitionFinished(FName LoadedLevelName);

	/** WaveTriggerVolume이 플레이어 진입 감지 후 호출. bRequiresTrigger 웨이브를 시작. */
	UFUNCTION(BlueprintCallable, Category = "Run|Wave")
	void RequestNextWave();

	/** 플레이어가 월드 보상 아이템 수령 시 호출. 나머지 보상 파괴 후 방 완료 조건을 검사한다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Reward")
	void NotifyRewardCollected(AMA_RoomRewardActor* CollectedReward);

	/** 방 안의 보물상자를 등록한다. 보상 수령 전에는 상호작용이 잠긴다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Treasure")
	void RegisterLuckyTreasureChest(AMA_LuckyTreasureChestActor* Chest);

	/** 보물상자 결과가 모두 처리됐을 때 호출. 남은 목표가 없으면 포탈을 연다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Treasure")
	void NotifyLuckyTreasureChestResolved(AMA_LuckyTreasureChestActor* Chest);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Treasure")
	bool CanInteractWithLuckyTreasureChests() const { return bRoomRewardResolved; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	ERoomPhase GetCurrentRoomPhase() const { return CurrentRoomPhase; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	bool AreExitPortalsUnlocked() const { return bExitPortalsUnlocked; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	int32 GetRemainingEnemyCount() const { return ActiveEnemies.Num() + PendingEnemySpawnCount; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Combat")
	TArray<AActor*> GetActiveEnemies() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	AMA_RoomAnchor* GetCurrentRoomAnchor() const { return CurrentRoomAnchor; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Wave")
	int32 GetCurrentWaveIndex() const { return CurrentWaveIndex; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Wave")
	int32 GetTotalWaveCount() const { return RoomWaves.Num(); }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Combo")
	float GetComboResetDelay() const { return ComboResetDelay; }

	/**
	 * 트리거 대기 중인 웨이브 인덱스 반환. 대기 중이 아니면 INDEX_NONE(-1).
	 * WaveTriggerVolume BeginPlay 타이밍 보정용 — bWaitingForTrigger 직접 접근 대체.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Wave")
	int32 GetPendingTriggerWaveIndex() const { return bWaitingForTrigger ? CurrentWaveIndex + 1 : INDEX_NONE; }

	// ── 델리게이트 ────────────────────────────────────────────────

	/** 웨이브 시작 시 브로드캐스트. WaveBarrier 닫힘 판단에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnWaveStarted OnWaveStarted;

	/** 웨이브의 모든 적 처치 시 브로드캐스트. WaveBarrier 열림 판단에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnWaveEnded OnWaveEnded;

	/** bRequiresTrigger 웨이브 준비 완료 시 브로드캐스트. WaveTriggerVolume이 수신해 활성화. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnWaveReadyToTrigger OnWaveReadyToTrigger;

	/** 전투 방 초기화 완료, 첫 웨이브 준비 직전에 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnRoomFightStarted OnRoomFightStarted;

	/** 적 수 변동 시 브로드캐스트. UI 카운터 갱신에 활용 가능. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnEnemyCountChanged OnEnemyCountChanged;

	/** 적이 ActiveEnemies에 등록될 때 브로드캐스트. HUD의 적 방향 표시 추적에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnEnemyRegistered OnEnemyRegistered;

	/** 적이 ActiveEnemies에서 제거될 때 브로드캐스트. HUD의 적 방향 표시 정리에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnEnemyUnregistered OnEnemyUnregistered;

	/** 모든 웨이브 클리어 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnRoomCleared OnRoomCleared;

	/** 보상 수령 완료 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnRewardCollected OnRewardCollected;

	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnExitPortalsUnlocked OnExitPortalsUnlocked;

	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnRoomTransitionStarted OnRoomTransitionStarted;

	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnRoomTransitionFinished OnRoomTransitionFinished;

	/** 보스 등록 시 브로드캐스트. PlayerHUD에서 보스 HP바 표시에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnBossSpawned OnBossSpawned;

	/** 보스 사망 시 브로드캐스트. PlayerHUD에서 보스 HP바 숨김에 사용. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Delegates")
	FOnBossDefeated OnBossDefeated;

	/** 사망 후 카메라 페이드 시작까지 대기 시간(초). */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Death")
	float DeathFadeDelay = 2.f;

	/** 카메라 암전 지속 시간(초). */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Death")
	float DeathFadeDuration = 1.5f;

	/** 암전 후 이동할 결과 레벨. */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Death")
	TSoftObjectPtr<UWorld> ResultLevel;

protected:
	virtual void BeginPlay() override;

	/**
	 * RoomDef.Waves를 복사하고 첫 웨이브 시작 방식 결정.
	 * bRequiresTrigger=true면 즉시 OnWaveReadyToTrigger, false면 FirstWaveDelay 후 StartNextWave.
	 */
	void InitializeWaves(const FRoomDefinition& RoomDef);

	/**
	 * CurrentWaveIndex를 증가시키며 빈 웨이브를 스킵하고 SpawnWaveEnemies 호출.
	 * 유효 적이 없는 웨이브는 경고 로그 후 다음으로 넘어감.
	 */
	void StartNextWave();

	/** Wave.Enemies를 순회해 RoomAnchor의 스폰 포인트에 적을 순차 스폰 예약 후 RegisterEnemy. */
	int32 SpawnWaveEnemies(const FWaveDefinition& Wave);

	/** 단일 적 스폰 예약을 처리하고 남은 스폰 수를 갱신한다. */
	void SpawnWaveEnemy(FEnemySpawnEntry Entry);

	void ApplyCurseEnhancementIfRolled(AMA_AICharacterBase* SpawnedAI) const;

	/** 현재 웨이브 적이 모두 정리됐을 때 다음 웨이브/클리어 흐름으로 진행한다. */
	void HandleWaveEnemiesDepleted();

	/** RoomDef.NPCSpawns를 순회해 RoomAnchor의 NPC 스폰 포인트에 NPC 스폰. */
	void SpawnRoomNPCs(const FRoomDefinition& RoomDef);

	void StartPressureGhostTimerIfNeeded();
	void SpawnPressureGhost();
	void ClearPressureGhost();
	void ShowPlayerMessage(const FText& Message, const FLinearColor& Color) const;

	/** 룸 클리어 처리. RunSubsystem에 통보 후 SpawnReward 호출. */
	void HandleRoomCleared();

	void GrantGemRoomReward(int32 RewardDepth) const;

	/** 룸 클리어 직후 보상 UI 전에 전투 잔여 액터를 정리한다. */
	void CleanupRoomClearActors() const;

	/**
	 * 룸 클리어 보상 선택 준비를 시작한다.
	 * 보상 규칙이 없으면 즉시 포탈을 열고, 후보/UI 생성 실패는 보상 단계를 완료 처리한다.
	 */
	void SpawnReward(int32 RewardDepth, ERoomType RewardRoomType, FName RewardRoomID);

	bool BuildRewardChoices(AMA_CharacterBase* Player, int32 RewardDepth, ERoomType RewardRoomType,
		TArray<FMA_RewardChoiceEntry>& OutChoices);
	EMA_RewardRarity PickRewardRarity(int32 RewardDepth, ERoomType RewardRoomType);
	void CacheRewardChoiceAssets();
	UMA_RewardRarityWeightData* ResolveRewardRarityWeightData();
	TSubclassOf<UMA_RewardChoiceWidget> ResolveRewardChoiceWidgetClass();
	void OpenPendingRewardChoiceWidget();
	bool OpenRewardChoiceWidget(AMA_CharacterBase* Player, const TArray<FMA_RewardChoiceEntry>& Choices);
	void CloseRewardChoiceWidget();
	void CompleteRewardChoice();
	bool ShouldOpenActiveSkillReplacement(AMA_CharacterBase* Player, const FMA_ResolvedReward& Reward) const;
	bool OpenActiveSkillReplacementForRewardChoice(AMA_CharacterBase* Player, int32 ChoiceIndex);
	void HandleActiveSkillReplacementRewardChoiceFinished(
		bool bAccepted,
		int32 SlotIndex,
		TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass,
		int32 ReplacedSkillLevel);
	void CompleteRoomRewardAndTryUnlockExitPortals();
	void DiscoverLuckyTreasureChests();
	void PruneLuckyTreasureChests();
	void EnablePendingLuckyTreasureChests();
	void TryUnlockExitPortalsAfterObjectives();

	/** RoomAnchor 레벨의 ExitPortal에 다음 방 후보를 할당하고 활성화한다. */
	void UnlockExitPortals();

	/** 유효하지 않은 WeakObjectPtr를 ActiveEnemies에서 제거. */
	void PruneInvalidEnemies();

	/** RunSubsystem의 현재 RoomID로 RoomPoolData에서 FRoomDefinition을 탐색. */
	const FRoomDefinition* FindCurrentRoomDefinition() const;

	/** 첫 웨이브 시작까지의 대기 시간 (초). */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Wave")
	float FirstWaveDelay = 0.0f;

	/** 웨이브 간 대기 시간 (초). bRequiresTrigger=false인 웨이브에만 적용. */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Wave")
	float BetweenWaveDelay = 2.0f;

	/** 웨이브 내 적을 순차 스폰할 때 각 스폰 사이의 대기 시간 (초). */
	UPROPERTY(EditDefaultsOnly, Category = "Run|Wave", meta = (ClampMin = "0.0"))
	float EnemySpawnInterval = 0.2f;

	/** 플레이어와 이 XY 거리보다 가까운 웨이브 적 스폰 후보는 버린다. 0이면 검사하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Wave|Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float EnemySpawnMinDistanceFromPlayer = 600.f;

	/** 플레이어와 이 XY 거리보다 먼 웨이브 적 스폰 후보는 버린다. 0이면 검사하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Wave|Spawn", meta = (ClampMin = "0.0", Units = "cm"))
	float EnemySpawnMaxDistanceFromPlayer = 0.f;

	/** 이 시간 동안 직접 처치를 추가로 하지 못하면 Combo가 0으로 초기화된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Combo", meta = (ClampMin = "0.0", Units = "s"))
	float ComboResetDelay = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run|Pressure Ghost")
	TSubclassOf<AMA_RoomPressureGhost> PressureGhostClass;

	UPROPERTY(EditDefaultsOnly, Category = "Run|Pressure Ghost", meta = (ClampMin = "0.0"))
	float PressureGhostSpawnDelay = 75.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run|Pressure Ghost", meta = (ClampMin = "0.0"))
	float PressureGhostSpawnDistance = 3500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Pressure Ghost|Message")
	FText PressureGhostSpawnMessage = NSLOCTEXT("MA_RunGameMode", "PressureGhostSpawnMessage", "Something is chasing you.");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Pressure Ghost|Message")
	FLinearColor PressureGhostSpawnMessageColor = FLinearColor(1.f, 0.08f, 0.03f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Reward|Message")
	FText RewardAvailableMessage = NSLOCTEXT("MA_RunGameMode", "RewardAvailableMessage", "Reward is available.");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Reward|Message")
	FLinearColor RewardAvailableMessageColor = FLinearColor(0.95f, 0.78f, 0.28f, 1.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Reward|Message")
	FText NextRoomAvailableMessage = NSLOCTEXT("MA_RunGameMode", "NextRoomAvailableMessage", "The next room is open.");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Reward|Message")
	FLinearColor NextRoomAvailableMessageColor = FLinearColor(0.45f, 0.75f, 1.f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run|Reward", meta = (ClampMin = "1", ClampMax = "3"))
	int32 RewardChoiceCount = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Run|Reward", meta = (ClampMin = "1"))
	int32 RewardChoiceGenerationAttemptsPerSlot = 16;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Reward", meta = (ClampMin = "0.0", Units = "s"))
	float RewardChoiceOpenDelay = 0.f;

	/** WaveTriggerVolume 진입을 기다리는 중인지. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Wave")
	bool bWaitingForTrigger = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	ERoomPhase CurrentRoomPhase = ERoomPhase::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	bool bExitPortalsUnlocked = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<AMA_RoomAnchor> CurrentRoomAnchor;

	/** 현재 방의 웨이브 목록. NotifyRoomLoaded 시 FRoomDefinition.Waves에서 복사. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Wave")
	TArray<FWaveDefinition> RoomWaves;

	/** 현재 진행 중인 웨이브 인덱스. -1이면 아직 시작 전. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Wave")
	int32 CurrentWaveIndex = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TArray<TObjectPtr<AMA_RoomRewardActor>> SpawnedRewards;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<UMA_RewardChoiceWidget> ActiveRewardChoiceWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<AMA_CharacterBase> RewardChoosingPlayer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TArray<FMA_RewardChoiceEntry> CurrentRewardChoices;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	int32 PendingActiveSkillReplacementChoiceIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UMA_RewardRarityWeightData> CachedRewardRarityWeightData;

	UPROPERTY(Transient)
	TSubclassOf<UMA_RewardChoiceWidget> CachedRewardChoiceWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UMA_RewardItemPoolData> CachedRewardItemPool;

	UPROPERTY(Transient)
	TObjectPtr<UMA_RewardTokenPayloadDataAsset> CachedRewardTokenPayloadData;

	UPROPERTY(Transient)
	TObjectPtr<UMA_RarityColorData> CachedRarityColorData;

	UPROPERTY(Transient)
	TObjectPtr<UMA_ElementVisualData> CachedElementVisualData;

	UPROPERTY(Transient)
	TObjectPtr<UMA_SetEffectDataAsset> CachedSetEffectData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Treasure")
	bool bRoomRewardResolved = false;

	TArray<TWeakObjectPtr<AMA_LuckyTreasureChestActor>> PendingLuckyTreasureChests;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Pressure Ghost")
	TArray<TObjectPtr<AMA_RoomPressureGhost>> SpawnedPressureGhosts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Pressure Ghost")
	bool bPressureGhostEnabledForCurrentRoom = false;

	/** WeakPtr로 관리해 액터 소멸 시 자동 무효화. PruneInvalidEnemies로 정리. */
	TArray<TWeakObjectPtr<AActor>> ActiveEnemies;

	/** 타이머로 아직 스폰 대기 중인 적 수. 0이 되기 전에는 웨이브 종료 판정을 하지 않는다. */
	int32 PendingEnemySpawnCount = 0;

	FTimerHandle WaveTimerHandle;
	FTimerHandle DeathTimerHandle;
	FTimerHandle PressureGhostTimerHandle;
	FTimerHandle RewardChoiceOpenTimerHandle;
	TArray<FTimerHandle> EnemySpawnTimerHandles;

private:
	UFUNCTION()
	void HandleRewardChoiceSelected(int32 ChoiceIndex);

	UFUNCTION()
	void HandlePlayerDead();
	void StartDeathFade();
	void OpenResultLevel();
};
