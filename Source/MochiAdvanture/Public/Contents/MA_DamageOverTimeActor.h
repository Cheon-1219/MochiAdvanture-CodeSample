#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/MA_RoomClearCleanupInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Utility/MA_DamageTargetPolicy.h"
#include "MA_DamageOverTimeActor.generated.h"

class UNiagaraComponent;
class USphereComponent;
class UPrimitiveComponent;
class UDamageType;
class UNavModifierComponent;
class UNavArea;

UCLASS()
class MOCHIADVANTURE_API AMA_DamageOverTimeActor : public AActor, public IMA_RoomClearCleanupInterface, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_DamageOverTimeActor();

	UFUNCTION(BlueprintCallable, Category = "Damage Over Time")
	void InitializeDamageOverTime(
		float InDamage,
		float InDamageInterval,
		float InDamageRadius,
		float InDuration,
		TSubclassOf<UDamageType> InDamageTypeClass,
		EMADamageTargetPolicy InTargetPolicy
	);

	UFUNCTION(BlueprintCallable, Category = "Damage Over Time")
	void AddIgnoredActor(AActor* Actor);

	virtual void HandleRoomClearCleanup_Implementation() override;
	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage Over Time")
	TObjectPtr<USphereComponent> DamageSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage Over Time|AI")
	TObjectPtr<UNavModifierComponent> NavModifier;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damage Over Time|VFX")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time", meta = (ClampMin = "0.0"))
	float DamageRadius = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time|Damage", meta = (ClampMin = "0.0"))
	float Damage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time|Damage", meta = (ClampMin = "0.05"))
	float DamageInterval = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time|Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time|AI")
	TSubclassOf<UNavArea> HazardAreaClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time|VFX", meta = (ClampMin = "0.0"))
	float ExpireDestroyDelay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Over Time")
	EMADamageTargetPolicy TargetPolicy = EMADamageTargetPolicy::AllCharactersAndDamageable;

	UFUNCTION(BlueprintImplementableEvent, Category = "Damage Over Time")
	void OnDamageOverTimeExpired();

	UFUNCTION(BlueprintNativeEvent, Category = "Damage Over Time")
	void ApplyDamageOverTime(AActor* Target);
	virtual void ApplyDamageOverTime_Implementation(AActor* Target);

private:
	UFUNCTION()
	void OnDamageSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDamageSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void RefreshDamageSphere();
	void ApplyDamageSphereCollisionPolicy();
	void ProcessOverlappingTargets();
	void ExpireDamageOverTime();
	void ClearDamageTimers();
	bool IsActorIgnored(AActor* Actor) const;
	bool CanDamageTarget(AActor* Actor) const;
	void StartDamaging(AActor* Target);
	void StopDamaging(AActor* Target);

	UPROPERTY()
	TArray<TObjectPtr<AActor>> IgnoredActors;

	FTimerHandle ExpireTimerHandle;
	TMap<TWeakObjectPtr<AActor>, FTimerHandle> DamageTimers;
	TMap<TWeakObjectPtr<AActor>, int32> OverlapCounts;
};
