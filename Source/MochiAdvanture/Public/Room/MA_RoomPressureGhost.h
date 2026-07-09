#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/MA_RoomClearCleanupInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "MA_RoomPressureGhost.generated.h"

class AMA_DamageOverTimeActor;
class UNiagaraComponent;
class USceneComponent;
class UDamageType;

/**
 * 방 클리어가 지연될 때 등장해 플레이어를 압박하는 불사 추적 액터.
 * 일반 적 카운트와 웨이브 클리어 판정에는 포함하지 않는다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomPressureGhost : public AActor, public IMA_RoomClearCleanupInterface, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_RoomPressureGhost();

	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void HandleRoomClearCleanup_Implementation() override;
	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Ghost")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|VFX")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Movement", meta = (ClampMin = "0.0"))
	float MaxSpeed = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Movement", meta = (ClampMin = "0.0"))
	float Acceleration = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Damage")
	TSubclassOf<AMA_DamageOverTimeActor> ContactDamageActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Damage", meta = (ClampMin = "0.0"))
	float ContactDamage = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Damage", meta = (ClampMin = "0.05"))
	float ContactDamageInterval = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Damage", meta = (ClampMin = "0.0"))
	float ContactDamageRadius = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Ghost|Damage")
	TSubclassOf<UDamageType> ContactDamageTypeClass;

private:
	void InitializeTarget();
	void SpawnContactDamageActor();
	void DestroyContactDamageActor();

	UPROPERTY()
	TObjectPtr<AActor> TargetActor;

	UPROPERTY()
	TObjectPtr<AMA_DamageOverTimeActor> ContactDamageActor;

	FVector Velocity = FVector::ZeroVector;
};
