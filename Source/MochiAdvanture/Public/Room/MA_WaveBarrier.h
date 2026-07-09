#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_WaveBarrier.generated.h"

/**
 * 서브레벨에 배치되는 웨이브 차단막.
 * GameMode의 OnWaveStarted / OnWaveEnded를 구독해
 * 지정한 웨이브 인덱스에 닫히고(Close) 열린다(Open).
 *
 * CloseOnWaveIndex / OpenOnWaveIndex = -1이면 해당 이벤트에 반응하지 않음.
 * 메시·콜리전·애니메이션은 Blueprint에서 구현.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_WaveBarrier : public AActor
{
	GENERATED_BODY()

public:
	AMA_WaveBarrier();

	/** 지정된 웨이브가 시작될 때 Blueprint에서 닫힘 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Wave|Barrier")
	void OnBarrierClosed(int32 WaveIndex, int32 TotalWaves);

	/** 지정된 웨이브가 끝날 때 Blueprint에서 열림 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Wave|Barrier")
	void OnBarrierOpened(int32 WaveIndex, int32 TotalWaves);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleWaveStarted(int32 WaveIndex, int32 TotalWaves);

	UFUNCTION()
	void HandleWaveEnded(int32 WaveIndex, int32 TotalWaves);

	/** 이 웨이브 시작 시 닫힘. 0 = 첫 번째 웨이브, -1 = 반응 안 함. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|Barrier", meta = (ClampMin = "-1"))
	int32 CloseOnWaveIndex = -1;

	/** 이 웨이브 종료 시 열림. 0 = 첫 번째 웨이브, -1 = 반응 안 함. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|Barrier", meta = (ClampMin = "-1"))
	int32 OpenOnWaveIndex = -1;
	
	UPROPERTY()
	TObjectPtr<class USceneComponent> RootComp;
};
