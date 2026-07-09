#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_WaveTriggerVolume.generated.h"

class UBoxComponent;

/**
 * 서브레벨에 배치되는 웨이브 트리거 볼륨.
 * GameMode의 OnWaveReadyToTrigger를 구독하며, TriggerWaveIndex가 일치하면 활성화.
 * 활성화된 상태에서 플레이어가 진입하면 GameMode::RequestNextWave()를 호출.
 * 트리거 후에는 다음 OnWaveReadyToTrigger가 올 때까지 비활성 상태를 유지.
 *
 * 비주얼(활성/비활성 표시)은 Blueprint에서 구현.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_WaveTriggerVolume : public AActor
{
	GENERATED_BODY()

public:
	AMA_WaveTriggerVolume();

	/** 볼륨이 활성화됐을 때 Blueprint에서 비주얼 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Wave")
	void OnTriggerActivated(int32 PendingWaveIndex, int32 TotalWaves);

	/** 트리거가 발동돼 비활성화됐을 때 Blueprint에서 비주얼 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Wave")
	void OnTriggerDeactivated();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	/** OnWaveReadyToTrigger 수신 시 TriggerWaveIndex와 일치하면 bActive=true로 전환. */
	UFUNCTION()
	void HandleWaveReadyToTrigger(int32 PendingWaveIndex, int32 TotalWaves);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	TObjectPtr<UBoxComponent> TriggerBox;

	/** 이 볼륨이 반응할 웨이브 인덱스. 0 = 첫 번째 웨이브. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0"))
	int32 TriggerWaveIndex = 0;

	/** 현재 플레이어 진입을 받을 수 있는 상태인지. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bActive = false;
};
