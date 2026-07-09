#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_SoulPickup.generated.h"

class USphereComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class MOCHIADVANTURE_API AMA_SoulPickup : public AActor
{
	GENERATED_BODY()

public:
	AMA_SoulPickup();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soul")
	int32 SoulAmount = 1;

	UFUNCTION(BlueprintCallable, Category = "Soul")
	void SetSoulAmount(int32 NewSoulAmount);

	UFUNCTION(BlueprintCallable, Category = "Soul|Attract")
	void StartAttractingToPlayer();

	UFUNCTION(BlueprintCallable, Category = "Soul|Burst")
	void LaunchBurstThenAttract(FVector BurstOffset, float BurstDuration, float AttractDelay);

	/** 플레이어에게 끌려가는 가속도 (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soul|Attract")
	float AttractAcceleration = 4000.f;

	/** 이 거리 이내로 들어오면 즉시 수거. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soul|Attract")
	float CollectRadius = 80.f;

	/** 수거 후 기본 Niagara를 Deactivate한 뒤 Actor를 제거하기까지의 지연 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soul|VFX", meta = (ClampMin = "0.0"))
	float CollectDestroyDelay = 0.35f;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soul")
	TObjectPtr<USphereComponent> OverlapSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soul|VFX")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	/** SoulAmount가 이 값일 때 MinSoulVisualScale을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|Scale")
	float ScaleMinSoulAmount = 10.f;

	/** SoulAmount가 이 값 이상일 때 MaxSoulVisualScale을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|Scale")
	float ScaleMaxSoulAmount = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|Scale", meta = (ClampMin = "0.0"))
	float MinSoulVisualScale = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|Scale", meta = (ClampMin = "0.0"))
	float MaxSoulVisualScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|Scale", meta = (ClampMin = "0.0"))
	float BaseOverlapSphereRadius = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|VFX")
	TObjectPtr<UNiagaraSystem> CollectVFX;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul|SFX")
	TObjectPtr<USoundBase> CollectSFX;

	/** 수거 시 호출. Blueprint에서 사운드/나이아가라 등 비주얼 처리 후 Super 호출. */
	UFUNCTION(BlueprintNativeEvent, Category = "Soul")
	void Collect();
	virtual void Collect_Implementation();

private:
	UFUNCTION()
	void OnSphereOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void StartAttracting(int32 WaveIndex, int32 TotalWaves);

	float CalculateSoulVisualScale() const;
	void ApplySoulScale();
	bool NiagaraSystemHasFloatParameter(UNiagaraSystem* NiagaraSystem, FName ParameterName) const;
	void PlayCollectEffects() const;
	void RequestCollect();
	void DisablePickupInteraction();

	FVector CurrentVelocity = FVector::ZeroVector;
	FVector BurstStartLocation = FVector::ZeroVector;
	FVector BurstTargetLocation = FVector::ZeroVector;
	float BurstDuration = 0.f;
	float BurstElapsed = 0.f;
	float PendingAttractDelay = 0.f;
	bool bAttracting = false;
	bool bBursting = false;
	bool bWaitingToAttract = false;
	bool bCollectionRequested = false;
	bool bCollectionFinalized = false;
};
