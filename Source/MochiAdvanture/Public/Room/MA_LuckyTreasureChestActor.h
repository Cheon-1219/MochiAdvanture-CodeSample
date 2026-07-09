#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Room/MA_RoomPoolData.h"
#include "GameFramework/Actor.h"
#include "Interface/MA_InteractableInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "MA_LuckyTreasureChestActor.generated.h"

class AMA_AICharacterBase;
class AMA_CharacterBase;
class AMA_RoomRewardActor;
class AMA_SoulPickup;
class AMA_TelegraphActor;
class UCameraShakeBase;
class UDamageType;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USphereComponent;
class UStaticMeshComponent;
class USoundBase;
class UWidgetComponent;
class UMA_RewardInfoWidget;
class UNiagaraSystem;

UENUM(BlueprintType)
enum class EMA_LuckyTreasureChestOutcomeType : uint8
{
	Soul,
	RewardActor,
	Token,
	EnemyTrap,
	ExplosionTrap,
	Empty
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_LuckyTreasureChestOutcomeTypeWeight
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outcome")
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome")
	EMA_LuckyTreasureChestOutcomeType Type = EMA_LuckyTreasureChestOutcomeType::Soul;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome", meta = (ClampMin = "0.0"))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_LuckyTreasureChestOutcome
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outcome")
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome")
	EMA_LuckyTreasureChestOutcomeType Type = EMA_LuckyTreasureChestOutcomeType::Soul;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome", meta = (ClampMin = "0.0", ToolTip = "Type이 선택된 뒤, 같은 Type Outcome들 사이에서 사용하는 가중치입니다."))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "1", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	int32 SoulPickupCountMin = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "1", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	int32 SoulPickupCountMax = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	int32 SoulAmountPerPickupMin = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	int32 SoulAmountPerPickupMax = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	TSubclassOf<AMA_SoulPickup> SoulPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulBurstDistanceMin = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulBurstDistanceMax = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulBurstDurationMin = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulBurstDurationMax = 0.38f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulSpawnZOffset = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Soul", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Soul", EditConditionHides))
	float SoulAttractDelay = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Reward", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::RewardActor", EditConditionHides))
	EMA_RewardRarity RewardRarity = EMA_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Token", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::Token", EditConditionHides))
	TArray<TSubclassOf<AMA_RoomRewardActor>> RewardActorClasses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|Reward", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::RewardActor || Type == EMA_LuckyTreasureChestOutcomeType::Token", EditConditionHides))
	FTransform RewardSpawnOffset = FTransform(FRotator::ZeroRotator, FVector(100.f, 0.f, 0.f));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|EnemyTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::EnemyTrap", EditConditionHides))
	TArray<TSubclassOf<AMA_AICharacterBase>> EnemyClasses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|EnemyTrap", meta = (ClampMin = "1", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::EnemyTrap", EditConditionHides))
	int32 EnemyCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|EnemyTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::EnemyTrap", EditConditionHides))
	float EnemySpawnRadius = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float ExplosionDelay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float WarningTargetScaleMultiplier = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FLinearColor WarningTargetColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float WarningStartAlpha = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float WarningTargetAlpha = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FName WarningColorParameterName = TEXT("HitFlashColor");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FName WarningAlphaParameterName = TEXT("HitFlashAlpha");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float ExplosionDamage = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float ExplosionRadius = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TSubclassOf<UDamageType> ExplosionDamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TSubclassOf<AMA_TelegraphActor> TelegraphActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TObjectPtr<UMaterialInterface> TelegraphMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FVector2D TelegraphHalfExtent = FVector2D(250.f, 250.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FTransform TelegraphOffsetTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TObjectPtr<UNiagaraSystem> ExplosionVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	FVector ExplosionVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TObjectPtr<USoundBase> ExplosionSFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	TSubclassOf<UCameraShakeBase> ExplosionCameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float ShakeInnerRadius = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float ShakeOuterRadius = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	bool bDrawDebugExplosion = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outcome|ExplosionTrap", meta = (ClampMin = "0.0", EditCondition = "Type == EMA_LuckyTreasureChestOutcomeType::ExplosionTrap", EditConditionHides))
	float DebugDrawTime = 1.f;
};

UCLASS()
class MOCHIADVANTURE_API AMA_LuckyTreasureChestActor : public AActor, public IMA_InteractableInterface, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_LuckyTreasureChestActor();

	UFUNCTION(BlueprintCallable, Category = "Treasure")
	void SetInteractionEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Treasure")
	bool RevealChestOutcome();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Treasure")
	bool IsInteractionEnabled() const { return bInteractionEnabled; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Treasure")
	bool IsResolved() const { return bResolved; }

	UFUNCTION()
	virtual void HandleRoomTransitionCleanup_Implementation() override;

	virtual void OnInteractTriggered_Implementation(AMA_CharacterBase* Player) override;

protected:
	virtual void Tick(float DeltaTime) override;
	virtual void PostLoad() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Treasure")
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Treasure")
	TObjectPtr<UStaticMeshComponent> ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Treasure")
	TObjectPtr<UWidgetComponent> InfoWidgetComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure", meta = (ClampMin = "0.0"))
	float InteractionRadius = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure|Debug", meta = (ToolTip = "테스트용입니다. true면 RoomReward 수령 전에도 BeginPlay부터 상호작용을 허용합니다."))
	bool bStartInteractableForDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure")
	FMA_RewardItemInfo ChestInfo;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Treasure|UI")
	TSubclassOf<UMA_RewardInfoWidget> InfoWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure|Outcome", meta = (TitleProperty = "DisplayTitle", ToolTip = "먼저 Type을 이 가중치로 뽑고, 그 다음 Outcomes에서 같은 Type 항목을 다시 Weight로 뽑습니다. 비워두면 기존처럼 Outcomes 전체 Weight로 직접 뽑습니다."))
	TArray<FMA_LuckyTreasureChestOutcomeTypeWeight> OutcomeTypeWeights;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure|Outcome", meta = (TitleProperty = "DisplayTitle"))
	TArray<FMA_LuckyTreasureChestOutcome> Outcomes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure|Outcome")
	FMA_LuckyTreasureChestOutcome FallbackOutcome;

	UFUNCTION(BlueprintImplementableEvent, Category = "Treasure")
	void OnChestOpened(AMA_CharacterBase* Player);

	UFUNCTION(BlueprintImplementableEvent, Category = "Treasure")
	void OnChestInteractionEnabled();

	UFUNCTION(BlueprintImplementableEvent, Category = "Treasure")
	void OnChestResolved();

private:
	UFUNCTION()
	void OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleSpawnedRewardCollected(AMA_RoomRewardActor* Reward);

	UFUNCTION()
	void HandleTrapEnemyDied(AMA_AICharacterBase* DeadAI);

	UFUNCTION()
	void HandleTrapEnemyDestroyed(AActor* DestroyedActor);

	void RegisterInitialOverlappingPlayer();
	bool RegisterOverlappingPlayer(AMA_CharacterBase* Player);
	void UnregisterOverlappingPlayer(AMA_CharacterBase* Player);
	void OnPlayerInteract();
	void ShowInfoWidget();
	void HideInfoWidget();
	void OpenChest(AMA_CharacterBase* Player);
	const FMA_LuckyTreasureChestOutcome& PickOutcome() const;
	bool PickOutcomeType(EMA_LuckyTreasureChestOutcomeType& OutType) const;
	const FMA_LuckyTreasureChestOutcome& PickOutcomeForType(EMA_LuckyTreasureChestOutcomeType Type) const;
	const FMA_LuckyTreasureChestOutcome& PickFlatOutcome() const;
	void ResolveOutcome(const FMA_LuckyTreasureChestOutcome& Outcome, AMA_CharacterBase* Player);
	void SpawnSoulOutcome(const FMA_LuckyTreasureChestOutcome& Outcome);
	void SpawnRewardOutcome(const FMA_LuckyTreasureChestOutcome& Outcome);
	void SpawnTokenOutcome(const FMA_LuckyTreasureChestOutcome& Outcome);
	void SpawnEnemyTrapOutcome(const FMA_LuckyTreasureChestOutcome& Outcome);
	void StartExplosionTrapOutcome(const FMA_LuckyTreasureChestOutcome& Outcome, AMA_CharacterBase* Player);
	void Explode();
	void ApplyExplosionDamage(const FMA_LuckyTreasureChestOutcome& Outcome);
	void StartExplosionWarningEffect(const FMA_LuckyTreasureChestOutcome& Outcome);
	void StopExplosionWarningEffect(bool bResetScale);
	void UpdateExplosionWarningEffect(float DeltaTime);
	void InitializeWarningDynamicMaterials();
	AMA_TelegraphActor* SpawnExplosionTelegraph(const FMA_LuckyTreasureChestOutcome& Outcome);
	void DestroyExplosionTelegraph();
	void ResolveChest();
	void NotifyGameModeResolved();
	void CleanupPlayerInteraction();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OverlappingPlayer;

	UPROPERTY()
	TObjectPtr<AMA_RoomRewardActor> SpawnedRewardActor;

	TArray<TWeakObjectPtr<AMA_AICharacterBase>> PendingTrapEnemies;
	TArray<TObjectPtr<UMaterialInstanceDynamic>> WarningDynamicMaterials;
	TObjectPtr<AMA_TelegraphActor> ActiveTelegraph;
	FMA_LuckyTreasureChestOutcome ActiveExplosionOutcome;
	FMA_LuckyTreasureChestOutcome PendingOutcome;
	TObjectPtr<AMA_CharacterBase> PendingOutcomePlayer;
	FVector WarningBaseScale = FVector::OneVector;
	float WarningDuration = 0.f;
	float WarningElapsed = 0.f;
	FTimerHandle ExplosionTimerHandle;
	FDelegateHandle InteractDelegateHandle;
	bool bWarningEffectActive = false;
	bool bInteractionEnabled = false;
	bool bOpened = false;
	bool bResolved = false;
	bool bOutcomeReady = false;
	bool bOutcomeRevealed = false;
};
