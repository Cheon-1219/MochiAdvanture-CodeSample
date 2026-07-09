#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Interface/MA_AimTargetInterface.h"
#include "Interface/MA_DamagableInterface.h"
#include "Interface/MA_RoomEnemyInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Notify/AnimNotify_AI_HandleBaseAttackNotify.h"
#include "Player/MA_CharacterBase.h"
#include "MA_AICharacterBase.generated.h"

struct FAIDamageConstructor;
class AMA_AICharacterBase;
class AMA_TelegraphActor;
class AMA_CharacterBase;
class AMA_LuckyTreasureChestActor;
class AMA_SoulPickup;
class UBehaviorTree;
class UCameraShakeBase;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class USkeletalMeshComponent;
class UMA_EnemyHealthBarWidget;
class UMA_DamageNumberWidget;
class UMA_FootRingComponent;
struct FGameplayTagContainer;
struct FGameplayTag;

/** Telegraph 생성 시점의 위치/회전/크기를 캡처해 보관. 실제 공격 판정에 재사용. */
USTRUCT(BlueprintType)
struct FCapturedTelegraphData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FRotator WorldRotation = FRotator::ZeroRotator;

	/** 박스 반크기 (cm). X=가로, Y=세로. */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FVector2D HalfExtent = FVector2D::ZeroVector;
};

/** AI 캐릭터 스탯 세트. 에디터에서 설정하며, Health는 BeginPlay에서 MaxHealth로 초기화. */
USTRUCT(BlueprintType)
struct FAICharacterStatsSet
{
	GENERATED_BODY()

	/** 보스 HP바 등 UI에 표시되는 이름. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 100.f;

	/** 런타임 체력. BeginPlay에서 MaxHealth로 초기화. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	float Health = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float Damage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MoveSpeed = 300.f;

	/** 피격 시 플래시 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual")
	FLinearColor HitFlashColor = FLinearColor::Red;

	/** 피격 플래시 최대 불투명도 (0~1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HitFlashMaxAlpha = 0.7f;

	/** 피격 플래시가 0까지 사라지는 시간 (초). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual", meta = (ClampMin = "0.01"))
	float HitFlashFadeDuration = 0.2f;

	/** 사망 시 드롭하는 Soul 최솟값. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul Drop", meta = (ClampMin = "0"))
	int32 SoulDropMin = 1;

	/** 사망 시 드롭하는 Soul 최댓값. SoulDropMin 이상이어야 함. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soul Drop", meta = (ClampMin = "0"))
	int32 SoulDropMax = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Experience", meta = (ClampMin = "0", ToolTip = "사망 시 플레이어 런 경험치에 즉시 더할 수량입니다."))
	int32 ExperienceReward = 10;
};

/** 보스 체력 변경 시 브로드캐스트. PlayerHUD에서 구독해 보스 HP바 갱신. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBossHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAICharacterDead, AMA_AICharacterBase*, DeadAI);

UCLASS()
class MOCHIADVANTURE_API AMA_AICharacterBase : public ACharacter, public IMA_AimTargetInterface, public IMA_DamagableInterface, public IMA_RoomTransitionCleanupInterface, public IMA_RoomEnemyInterface
{
	GENERATED_BODY()

public:
	AMA_AICharacterBase();

	virtual void Tick(float DeltaTime) override;

	// ── 보스 ──────────────────────────────────────────────────────

	/** true면 RegisterEnemy 시 OnBossSpawned, 사망 시 OnBossDefeated 브로드캐스트. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss")
	bool bIsBoss = false;

	UPROPERTY(BlueprintAssignable, Category = "Death")
	FOnAICharacterDead OnAIDied;

	/** 보스 체력 변경 시 브로드캐스트. PlayerHUD 보스 HP바에서 구독. */
	UPROPERTY(BlueprintAssignable, Category = "Boss")
	FOnBossHealthChanged OnBossHealthChanged;

	// ── Telegraph ─────────────────────────────────────────────────

	/**
	 * Telegraph 액터를 이 AI 기준 오프셋 위치에 스폰하고 캡처 데이터를 캐시.
	 * TelegraphName을 지정하면 GetCapturedTelegraphByName()으로 이름별 조회 가능.
	 * NAME_None이면 GetCapturedTelegraph()(마지막 스폰)로만 접근 가능 — 하위 호환.
	 */
	AMA_TelegraphActor* SpawnTelegraph(
		TSubclassOf<AMA_TelegraphActor> InClass,
		UMaterialInterface* InMaterial,
		FVector2D InHalfExtent,
		const FTransform& InOffsetTransform,
		FName TelegraphName = NAME_None
	);

	/** 현재 타겟(플레이어) 위치 기준 오프셋에 Telegraph 스폰. TelegraphName 동일하게 지원. */
	AMA_TelegraphActor* SpawnTelegraphOnTarget(
		TSubclassOf<AMA_TelegraphActor> InClass,
		UMaterialInterface* InMaterial,
		FVector2D InHalfExtent,
		const FTransform& InOffsetTransform,
		FName TelegraphName = NAME_None
	);

	UFUNCTION(BlueprintCallable, Category = "Telegraph")
	void DestroyTelegraph(AMA_TelegraphActor* TelegraphActor);

	// ── 데미지 ────────────────────────────────────────────────────

	/** 이 AI 기준 오프셋 박스 범위 내 플레이어에게 데미지 적용. */
	UFUNCTION(BlueprintCallable, Category = "Damage")
	void ApplyBoxDamage(
		const FVector& InHalfExtent,
		const FTransform& InOffsetTransform,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	/** CapturedTelegraphData를 기준으로 박스 데미지 적용. Telegraph와 판정 위치를 일치시킬 때 사용. */
	UFUNCTION(BlueprintCallable, Category = "Damage")
	void ApplyBoxDamageFromCapture(
		const FCapturedTelegraphData& InCaptureData,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	/** 이 AI 기준 오프셋 원형 범위 내 플레이어에게 데미지 적용. */
	UFUNCTION(BlueprintCallable, Category = "Damage")
	void ApplyCircleDamage(
		float InRadius,
		const FTransform& InOffsetTransform,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	/** CapturedTelegraphData를 기준으로 원형 데미지 적용. */
	UFUNCTION(BlueprintCallable, Category = "Damage")
	void ApplyCircleDamageFromCapture(
		const FCapturedTelegraphData& InCaptureData,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	// ── AI 태그 ───────────────────────────────────────────────────
	// State.CC.Frozen, State.CC.Stun 등 AI 전용 상태 태그.
	// 태그 추가/제거 시 TagToBlackboardKey 맵을 통해 블랙보드도 자동 동기화.

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddAITag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddAITags(FGameplayTagContainer& InTags);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemoveAITag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemoveAITags(FGameplayTagContainer& InTags);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAITag(FGameplayTag InTag) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAllAITags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAnyAITags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	const FGameplayTagContainer& GetAITags() const;

	/** 특정 태그의 현재 보유 여부를 블랙보드 키에 반영. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void SyncBlackboardWithTag(const FGameplayTag& InTag, bool bHasTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void SyncBlackboardWithTagContainer(const FGameplayTagContainer& InTags, bool bHasTag);

	// ── 애니메이션 ────────────────────────────────────────────────

	/** AttackMontages 맵에서 Name에 해당하는 몽타주 재생. 없으면 무시. */
	UFUNCTION(BlueprintCallable, Category = "Montage")
	float PlayAnimMontageByFName(FName Name, float PlayRate = 1.f, FName StartSectionName = NAME_None);

	/** AnimNotify_AI_HandleBaseAttackNotify에서 호출. Blueprint에서 구체적인 처리 구현. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Montage")
	void HandleAnimNotifyEvent(const FName Name, const FAIDamageConstructor& Constructor);

	// ── Getter ────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Stats")
	const FAICharacterStatsSet& GetAIStats() const { return AIStats; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Soul Drop")
	int32 GetSoulDropMin() const { return AIStats.SoulDropMin; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Soul Drop")
	int32 GetSoulDropMax() const { return AIStats.SoulDropMax; }

	UFUNCTION(BlueprintCallable, Category = "Soul Drop")
	void SetSoulDropRange(int32 InSoulDropMin, int32 InSoulDropMax);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Experience")
	int32 GetExperienceReward() const { return AIStats.ExperienceReward; }

	UFUNCTION(BlueprintCallable, Category = "Experience")
	void SetExperienceReward(int32 InExperienceReward);

	UFUNCTION(BlueprintCallable, Category = "Treasure Drop")
	void SetLuckyChestDropEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Treasure Drop")
	bool CanDropLuckyChest() const { return bCanDropLuckyChest; }

	UFUNCTION(BlueprintCallable, Category = "Run|Curse")
	void ApplyCurseEnhancement(float HealthMultiplier, float DamageMultiplier, float ScaleMultiplier, float SpeedMultiplier);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	bool IsCurseEnhanced() const { return bCurseEnhanced; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	float GetAppliedCurseSpeedMultiplier() const { return AppliedCurseSpeedMultiplier; }

	virtual bool IsAlive_Implementation() const override;
	virtual void ForceKill_Implementation() override;

	/** AIStats.Damage * DamageMultiplier 로 최종 데미지를 반환. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Stats")
	float GetFinalDamage(float DamageMultiplier) const { return AIStats.Damage * DamageMultiplier; }

	UFUNCTION(BlueprintCallable, Category = "BehaviorTree")
	UBehaviorTree* GetBehaviorTree() { return BehaviorTreeClass; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "BehaviorTree")
	float GetBehaviorTreeStartDelay() const { return BehaviorTreeStartDelay; }

	UFUNCTION(BlueprintCallable, Category = "BehaviorTree")
	APawn* GetTargetActor() const { return TargetActor; }

	/** 마지막으로 SpawnTelegraph 호출 시 캡처된 위치/크기 데이터. (하위 호환용) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Telegraph")
	FCapturedTelegraphData GetCapturedTelegraph() const { return CapturedTelegraph; }

	/**
	 * TelegraphName으로 등록된 캡처 데이터 반환.
	 * 해당 이름이 없으면 빈 FCapturedTelegraphData 반환.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Telegraph")
	FCapturedTelegraphData GetCapturedTelegraphByName(FName TelegraphName) const;

	/** 이름별 캡처 맵 전체 반환. Blueprint에서 순회 시 사용. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Telegraph")
	const TMap<FName, FCapturedTelegraphData>& GetCapturedTelegraphMap() const { return CapturedTelegraphMap; }

	/** 발사 파라미터 오프셋 트랜스폼을 월드 좌표로 변환해 반환. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	FVector ResolveFireParams(const FTransform& OffsetTransform) const;

	// ── SFX / VFX ─────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "SFX")
	void PlayHitSFX();

	/** 피격 위치에 VFX 재생. ShotFromDirection으로 방향 계산. */
	UFUNCTION(BlueprintCallable, Category = "VFX")
	void PlayHitVFX(const FVector& SpawnLocation, const FVector& ShotFromDirection);

	/** 피격 위치에 데칼 VFX 재생. Point/Radial 데미지 핸들러에서 호출됨. */
	UFUNCTION(BlueprintCallable, Category = "VFX")
	void PlayDecalVFX(const FVector& SpawnLocation, const FRotator& Rotation);

	// ── 인터페이스 ────────────────────────────────────────────────

	UFUNCTION()
	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	void Dead();
	void HandleDamageReceived(float DamageAmount, const FVector& DamageNumberLocation, TSubclassOf<UDamageType> DamageTypeClass);

	/** 사망 시퀀스 시작. Blueprint에서 래그돌·디졸브 등 비주얼 처리 구현. */
	UFUNCTION(BlueprintNativeEvent, Category = "Death")
	void StartDeathSequence();

	UFUNCTION()
	void HandlePointDamage(
		AActor* DamagedActor, float Damage, AController* InstigatedBy,
		FVector HitLocation, UPrimitiveComponent* HitComponent, FName BoneName,
		FVector ShotFromDirection, const UDamageType* DamageType, AActor* DamageCauser
	);

	UFUNCTION()
	void HandleRadialDamage(
		AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		FVector Origin, const FHitResult& HitInfo, AController* InstigatedBy, AActor* DamageCauser
	);

	UFUNCTION()
	void InitializeHitFlashMaterials();

	UFUNCTION()
	void TriggerHitFlash();

	void TriggerHitScalePulse(float DamageAmount);
	void UpdateHitScalePulse(float DeltaTime);
	void ResetHitScalePulse();

	// ── 데이터 ────────────────────────────────────────────────────

	/** 현재 보유 중인 AI 상태 태그. State.CC.Frozen, State.CC.Stun 등. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FGameplayTagContainer AITags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FAICharacterStatsSet AIStats;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	bool bCurseEnhanced = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	float AppliedCurseHealthMultiplier = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	float AppliedCurseDamageMultiplier = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	float AppliedCurseScaleMultiplier = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Curse")
	float AppliedCurseSpeedMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Curse|Visual")
	TObjectPtr<UNiagaraSystem> CurseAuraVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Curse|Visual")
	FVector CurseAuraVFXScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run|Curse|Visual")
	FVector CurseAuraVFXRelativeLocation = FVector::ZeroVector;

	UPROPERTY()
	TArray<TObjectPtr<AMA_TelegraphActor>> ActiveTelegraphActors;

	/** 태그 → 블랙보드 키 이름 매핑. AddAITag/RemoveAITag 시 자동 동기화에 사용. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Tags")
	TMap<FGameplayTag, FName> TagToBlackboardKey;

	/** 공격 이름 → 몽타주 매핑. PlayAnimMontageByFName에서 조회. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage")
	TMap<FName, UAnimMontage*> AttackMontages;

	/** 피격 리액션 몽타주. TakeDamage 후 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage")
	UAnimMontage* HitReactMontage;

	/** 피격 시 Mesh 상대 스케일을 말랑하게 키웠다가 복귀시킬지 여부. Capsule/Nav/판정에는 영향 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse")
	bool bEnableHitScalePulse = true;

	/** 피격 직후 커지는 Scale 배율. 기본값은 전체 크기가 짧게 커졌다가 돌아오는 쫀득한 Pulse 느낌. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse", meta = (ClampMin = "0.01"))
	FVector HitScalePulseScale = FVector(1.14f, 1.14f, 1.14f);

	/** 원래 Scale에서 PulseScale까지 도달하는 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse", meta = (ClampMin = "0.0"))
	float HitScalePulseGrowDuration = 0.035f;

	/** PulseScale에서 원래 Scale로 안정되는 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse", meta = (ClampMin = "0.0"))
	float HitScalePulseRecoverDuration = 0.17f;

	/** 원래 Scale로 복귀할 때의 EaseOut 강도. 1이면 선형, 2 이상이면 초반에 빠르게 복귀하고 끝에서 천천히 안정됨. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse")
	float HitScalePulseRecoverEasePower = 2.f;

	/** DamageNumber 최대 크기 기준 데미지에서 기본 Scale 변화량에 곱할 최대 강도. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse", meta = (ClampMin = "1.0"))
	float HitScalePulseMaxIntensity = 2.4f;

	/** DamageNumber 최대 크기 기준 데미지에서 전체 Pulse 시간을 늘리는 최대 배율. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Visual|Scale Pulse", meta = (ClampMin = "1.0"))
	float HitScalePulseMaxDurationScale = 1.45f;

	/** 플레이어 주변 원형 영역에서 Mesh를 부분 fade할지 여부. 실제 마스크 계산은 AI 머티리얼에서 수행한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade")
	bool bEnablePlayerProximityFade = false;

	/** 플레이어 위치 기준으로 완전 fade 강도가 적용되는 반경(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade", meta = (ClampMin = "0.0"))
	float PlayerProximityFadeRadius = 160.f;

	/** Radius 바깥에서 원래 가시성으로 돌아가는 부드러운 전이 폭(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade", meta = (ClampMin = "1.0"))
	float PlayerProximityFadeSoftness = 80.f;

	/** Fade 중심부 최소 가시성. Masked+Dither 머티리얼에서 0.45~0.6 권장. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PlayerProximityFadeMinVisibility = 0.5f;

	/** 머티리얼 Scalar 파라미터: 이 AI에서 플레이어 주변 fade를 사용할지 여부. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade|Material")
	FName PlayerProximityFadeEnabledParameterName = TEXT("PlayerProximityFadeEnabled");

	/** 머티리얼 Scalar 파라미터: Fade 반경(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade|Material")
	FName PlayerProximityFadeRadiusParameterName = TEXT("PlayerProximityFadeRadius");

	/** 머티리얼 Scalar 파라미터: Fade 전이 폭(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade|Material")
	FName PlayerProximityFadeSoftnessParameterName = TEXT("PlayerProximityFadeSoftness");

	/** 머티리얼 Scalar 파라미터: 중심부 최소 가시성. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Player Proximity Fade|Material")
	FName PlayerProximityFadeMinVisibilityParameterName = TEXT("PlayerProximityFadeMinVisibility");

	/** 적 피격/사망 시 사용할 카메라 쉐이크. Monster BP에서 지정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UCameraShakeBase> DamageCameraShakeClass;

	/** MaxHealth 대비 이 비율 이하의 데미지는 피격 HitStop/Shake를 생략한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MinFeedbackDamageRatio = 0.1f;

	/** MaxHealth 대비 이 비율 이상이면 최대 피격 HitStop/Shake를 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MaxFeedbackDamageRatio = 0.5f;

	/** 최소 피격 연출의 TimeDilation. 값이 낮을수록 더 강하게 멈춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float MinHitStopTimeDilation = 0.12f;

	/** 최대 피격 연출의 TimeDilation. 값이 낮을수록 더 강하게 멈춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float MaxHitStopTimeDilation = 0.04f;

	/** 최소 피격 연출의 HitStop 지속 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MinHitStopDuration = 0.00375f;

	/** 최대 피격 연출의 HitStop 지속 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MaxHitStopDuration = 0.015f;

	/** 최소 피격 연출의 카메라 쉐이크 세기. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MinCameraShakeScale = 0.08f;

	/** 최대 피격 연출의 카메라 쉐이크 세기. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float MaxCameraShakeScale = 0.32f;

	/** 사망 시 고정 HitStop TimeDilation. 값이 낮을수록 더 강하게 멈춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float DeathHitStopTimeDilation = 0.05f;

	/** 사망 시 고정 HitStop 지속 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float DeathHitStopDuration = 0.03f;

	/** 사망 시 고정 카메라 쉐이크 세기. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float DeathCameraShakeScale = 0.36f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BehaviorTree")
	TObjectPtr<UBehaviorTree> BehaviorTreeClass;

	/** Possess 직후 BehaviorTree 시작을 지연할 시간. 스폰 직후 AI가 잠시 가만히 있도록 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BehaviorTree", meta = (ClampMin = "0.0", Units = "s"))
	float BehaviorTreeStartDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	FMACharacterSFXSet SFXSet;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FMACharacterVFXSet VFXSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "VFX|Foot Ring")
	TObjectPtr<UMA_FootRingComponent> FootRingComponent;

	/** OcclusionFade가 켜진 AI에서 CustomDepth/Stencil만 solid하게 기록하는 프록시 Mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual|Outline")
	TObjectPtr<USkeletalMeshComponent> OutlineStencilMesh;

	/** OutlineStencilMesh에 사용할 단순 Opaque 머티리얼. 비워두면 엔진 기본 Surface 머티리얼을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|Outline")
	TObjectPtr<UMaterialInterface> OutlineStencilProxyMaterial;

	/** BeginPlay에서 액터 위치에 랜덤 재생할 스폰 VFX 풀. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX|Spawn")
	TArray<TObjectPtr<UNiagaraSystem>> SpawnVFX;

	/** SpawnVFX 재생 시 GetActorScale3D()에 곱해지는 배율. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX|Spawn", meta = (ClampMin = "0.0"))
	float SpawnVFXScale = 1.f;

	/** 일반 적 체력바 위젯 클래스. Blueprint에서 설정. bIsBoss가 false일 때만 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UMA_EnemyHealthBarWidget> EnemyHealthBarWidgetClass;

	/** 기준 크기 적에게 적용할 체력바 DrawSize. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar")
	FVector2D EnemyHealthBarBaseDrawSize = FVector2D(120.f, 16.f);

	/** 체력바 배율 1.0으로 볼 Mesh XY 평균 폭(cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar", meta = (ClampMin = "1.0"))
	float EnemyHealthBarReferenceMeshWidth = 100.f;

	/** Mesh 크기 기반 체력바 최소 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar", meta = (ClampMin = "0.01"))
	float EnemyHealthBarMinScale = 0.75f;

	/** Mesh 크기 기반 체력바 최대 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar", meta = (ClampMin = "0.01"))
	float EnemyHealthBarMaxScale = 1.8f;

	/** 화면상 메시 상단에서 체력바까지 둘 픽셀 간격. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar", meta = (ClampMin = "0.0"))
	float EnemyHealthBarScreenPadding = 0.f;

	/** 체력바가 화면 밖으로 나가지 않도록 유지할 가장자리 픽셀 여백. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Health Bar", meta = (ClampMin = "0.0"))
	float EnemyHealthBarViewportMargin = 12.f;

	/** 피격 후 체력바가 사라지기까지의 시간 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	float HealthBarHideDelay = 2.0f;

	/** 데미지 숫자 위젯 클래스. Blueprint에서 설정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UMA_DamageNumberWidget> DamageNumberWidgetClass;

	/** Damage Number가 피격 위치에 완전히 겹치지 않도록 XY 평면에 더하는 랜덤 반경(cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Damage Number", meta = (ClampMin = "0.0"))
	float DamageNumberRandomOffsetRadius = 20.f;

	/** 사망 시 스폰할 Soul 픽업 클래스. Blueprint에서 설정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Soul Drop")
	TSubclassOf<AMA_SoulPickup> SoulPickupClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Treasure Drop")
	TSubclassOf<AMA_LuckyTreasureChestActor> LuckyChestClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Treasure Drop", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LuckyChestDropChance = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Treasure Drop")
	float LuckyChestSpawnZOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treasure Drop")
	bool bCanDropLuckyChest = true;

	/** 사망 → 래그돌 이후 디졸브 시작까지의 대기 시간 (초). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death")
	float RagdollToDissolveDelay = 1.5f;

	/** 디졸브 효과 지속 시간 (초). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death")
	float DissolveDuration = 2.0f;

	/** 사망 중 HitFlashColor에 넣을 어두운 색. 완전 검정보다 원래 색이 죽어 보이는 정도로 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death|Visual")
	FLinearColor DeathDimHitFlashColor = FLinearColor(0.025f, 0.022f, 0.02f, 1.f);

	/** 사망 중 어두운 HitFlashColor를 섞는 강도. 전체 알파가 아니라 HitFlashColor 블렌드 강도다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death|Visual", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeathDimHitFlashAlpha = 0.75f;

	/** 사망 Fade가 Mesh 전체에 걸리도록 플레이어 근접 Fade 반경을 임시로 크게 쓰는 값(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death|Visual", meta = (ClampMin = "0.0"))
	float DeathProximityFadeRadius = 100000.f;

	/** 사망 Fade에서 Mesh 전체가 같은 값에 가깝게 보이도록 사용할 전이 폭(cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Death|Visual", meta = (ClampMin = "1.0"))
	float DeathProximityFadeSoftness = 1.f;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> CurseAuraComponent;

	UPROPERTY()
	float CurrentHitFlashAlpha = 0.f;

	UPROPERTY()
	FVector OriginalMeshRelativeScale = FVector::OneVector;

	FVector ActiveHitScalePulseScale = FVector::OneVector;
	float ActiveHitScalePulseGrowDuration = 0.f;
	float ActiveHitScalePulseRecoverDuration = 0.f;
	bool bHitScalePulseActive = false;
	float HitScalePulseElapsed = 0.f;

private:
	void StartDissolve();
	void SpawnCurseAuraVFX();
	void DeactivateCurseAuraVFX();
	void TrySpawnLuckyTreasureChest();
	void UpdateHitAlpha(float DeltaTime);
	void UpdateDeathVisual(float DeltaTime);
	bool ShouldUseVisualTick() const;
	void RefreshVisualTickEnabled();
	void ApplyDeathVisualStaticMaterialParameters();
	void ApplyDeathVisualFadeMaterialParameters(float FadeAlpha);
	void TrackPlayerDamageInstigator(AController* EventInstigator, AActor* DamageCauser);
	void PlayDamageFeedback(float DamageAmount);
	void PlayDeathFeedback();
	void PlayFeedback(float TimeDilation, float Duration, float ShakeScale);
	void ApplyPlayerProximityFadeMaterialParameters();
	void ApplyPlayerProximityFadeMaterialParameters(UMaterialInstanceDynamic* MID);
	void ConfigureOutlineStencilRendering();

	UFUNCTION()
	void BindDelegate();

	/** 오버랩 결과에서 중복 액터를 제거하고 유효한 대상에만 데미지 적용. */
	void ApplyDamageToUniqueTargets(
		const TArray<FOverlapResult>& OverlapResults,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass
	);

	AMA_TelegraphActor* SpawnTelegraphInternal(
		TSubclassOf<AMA_TelegraphActor> InClass,
		UMaterialInterface* InMaterial,
		FVector2D InHalfExtent,
		const FTransform& InWorldTransform,
		FName TelegraphName
	);

	void ApplyBoxDamageInternal(
		const FVector& InWorldCenter,
		const FQuat& InWorldRotation,
		const FVector& InHalfExtent,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	void ApplyCircleDamageInternal(
		const FVector& InWorldCenter,
		float InRadius,
		float InDamage,
		TSubclassOf<UDamageType> InDamageTypeClass,
		bool bInDrawDebug,
		float InDebugDrawTime
	);

	void PlayRandomSFX(const TArray<USoundBase*>& SFXArray) const;

	/** VFXArray에서 랜덤 선택 후 스폰. 스케일 = GetActorScale3D() * VFXSet.Scale. */
	void PlayRandomVFX(const TArray<TObjectPtr<UNiagaraSystem>>& VFXArray, const FVector& Location, const FRotator& Rotation, float Scale) const;

	/** 현재 추적 중인 플레이어 Pawn. BehaviorTree의 타겟과 동기화. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<APawn> TargetActor;

	/** 마지막 SpawnTelegraph 호출 시 캡처된 데이터. 하위 호환용. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telegraph", meta = (AllowPrivateAccess = "true"))
	FCapturedTelegraphData CapturedTelegraph;

	/** TelegraphName → 캡처 데이터 맵. NAME_None으로 스폰된 것은 등록되지 않음. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telegraph", meta = (AllowPrivateAccess = "true"))
	TMap<FName, FCapturedTelegraphData> CapturedTelegraphMap;

	/** 일반 적 체력바 Viewport 위젯. bIsBoss=false일 때만 활성화. */
	UPROPERTY()
	TObjectPtr<UMA_EnemyHealthBarWidget> EnemyHealthBarWidget;

	FVector2D EnemyHealthBarDrawSize = FVector2D(120.f, 16.f);

	FTimerHandle HealthBarHideTimerHandle;

	void CreateEnemyHealthBarWidget();
	void ConfigureEnemyHealthBarWidget();
	void UpdateEnemyHealthBarScreenPosition();
	bool GetEnemyHealthBarScreenPosition(FVector2D& OutScreenPosition) const;
	void HideEnemyHealthBar();
	void SpawnDamageNumber(float Damage, const FVector& SpawnWorldLocation, TSubclassOf<UDamageType> DamageTypeClass);

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> LastDamageInstigatorCharacter;

	FTimerHandle DeathSequenceTimerHandle;
	bool bIsDead = false;
	bool bIsDissolving = false;
	float DissolveElapsed = 0.f;
	float DeathVisualElapsed = 0.f;
};
