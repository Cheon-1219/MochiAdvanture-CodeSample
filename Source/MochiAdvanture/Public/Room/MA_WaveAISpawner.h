#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/Interval.h"
#include "MA_WaveAISpawner.generated.h"

class AMA_AICharacterBase;
class USceneComponent;

/**
 * 웨이브 시작/종료에 맞춰 보조 AI를 반복 스폰하는 레벨 배치용 Actor.
 * 스폰한 AI는 RunGameMode에 Register하지 않고, 이 Spawner가 직접 추적/정리한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_WaveAISpawner : public AActor
{
	GENERATED_BODY()

public:
	AMA_WaveAISpawner();

	/** 외부 BP에서 수동으로 스폰 시작이 필요할 때 사용. */
	UFUNCTION(BlueprintCallable, Category = "Wave|AI Spawner")
	void StartSpawning();

	/** 외부 BP에서 수동으로 스폰 중지만 필요할 때 사용. 기존 소환 AI는 유지한다. */
	UFUNCTION(BlueprintCallable, Category = "Wave|AI Spawner")
	void StopSpawning();

	/** 스폰을 중지하고 이 Spawner가 만든 생존 AI를 사망 처리한다. */
	UFUNCTION(BlueprintCallable, Category = "Wave|AI Spawner")
	void StopSpawningAndKillSpawnedAI();

	/** 현재 추적 중인 유효 AI 수. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Wave|AI Spawner")
	int32 GetAliveSpawnedAICount() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleWaveStarted(int32 WaveIndex, int32 TotalWaves);

	UFUNCTION()
	void HandleWaveEnded(int32 WaveIndex, int32 TotalWaves);

	UFUNCTION()
	void HandleRoomCleared();

	UFUNCTION()
	void HandleRoomTransitionStarted(FName NextLevelName);

	void SpawnOneAI();
	void ApplyCurseEnhancementIfRolled(AMA_AICharacterBase* SpawnedAI) const;
	void HandleSpawnTimerElapsed();
	void ScheduleNextSpawn();
	void ClearSpawnTimer();
	void PruneSpawnedAI();
	float GetNextSpawnDelay() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Wave|AI Spawner")
	void OnSpawnerStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Wave|AI Spawner")
	void OnSpawnerStopped();

	UFUNCTION(BlueprintImplementableEvent, Category = "Wave|AI Spawner")
	void OnAISpawned(AMA_AICharacterBase* SpawnedAI);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	TObjectPtr<USceneComponent> RootComp;

	/** 스폰할 AI 클래스. AMA_AICharacterBase 기반 BP를 지정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	TSubclassOf<AMA_AICharacterBase> SpawnAIClass;

	/** 이 웨이브가 시작될 때 스폰을 시작한다. 0 = 첫 번째 웨이브, -1 = BeginPlay부터 계속 스폰. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ClampMin = "-1", ToolTip = "0 = first wave. -1 = ignore wave start/end and keep spawning from BeginPlay until room cleanup or transition."))
	int32 TargetWaveIndex = 0;

	/** 웨이브 시작 직후 1마리를 즉시 스폰할지 여부. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ToolTip = "If true, spawns once as soon as spawning starts. If false, the first spawn waits for SpawnInterval or RandomIntervalRange."))
	bool bSpawnImmediatelyOnWaveStart = true;

	/** 동시에 살아 있을 수 있는 최대 소환 AI 수. 0이면 스폰하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ClampMin = "0"))
	int32 MaxAliveCount = 3;

	/** 총 스폰 수 제한. -1이면 제한 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ClampMin = "-1"))
	int32 MaxTotalSpawnCount = -1;

	/** bUseRandomInterval이 false일 때 사용하는 고정 스폰 간격. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ClampMin = "0.01", EditCondition = "!bUseRandomInterval"))
	float SpawnInterval = 3.f;

	/** true이면 RandomIntervalRange 안에서 매번 다음 스폰 지연 시간을 뽑는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	bool bUseRandomInterval = false;

	/** 랜덤 스폰 간격 범위. bUseRandomInterval이 true일 때만 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner", meta = (ClampMin = "0.01", EditCondition = "bUseRandomInterval", EditConditionHides))
	FFloatInterval RandomIntervalRange = FFloatInterval(2.f, 5.f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	bool bSpawningEnabled = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	int32 TotalSpawnedCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave|AI Spawner")
	TArray<TObjectPtr<AMA_AICharacterBase>> SpawnedAIs;

private:
	FTimerHandle SpawnTimerHandle;
};
