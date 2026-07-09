#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Player/Components/MA_PlayerMovementComponent.h"
#include "Player/ActiveSkill/MA_ActiveSkillTypes.h"
#include "Player/Dodge/MA_DodgeTypes.h"
#include "PlayerState/MA_PlayerStateBase.h"
#include "MA_CharacterBase.generated.h"

class USpringArmComponent;

class UNiagaraSystem;
class UMaterialParameterCollection;
class UMaterialInstanceDynamic;
class UAnimInstance;
class USkeletalMesh;
struct FMAPlayerStatSet;
struct FGameplayTag;
struct FGameplayTagContainer;
class AMA_PlayerStateBase;
class AMA_GhostMeshActor;
class AMA_AICharacterBase;
class UMA_GeneralSettingsSubsystem;
class UMA_PlayerFloatingMessageWidget;
class UMA_FootRingComponent;
class UMA_DodgeComponent;
class UMA_ActiveSkillComponent;
class UMA_CameraEffectComponent;
class UMA_ComboComponent;
class UDamageType;

/** 매 프레임 갱신되는 런타임 수치. PlayerState의 FinalStats와 별개로 관리된다. */
USTRUCT(BlueprintType)
struct FMAPlayerRuntimeStatSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RuntimeStats")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RuntimeStats")
	float CurrentHealth = 100.f;
};

/** 피격/공격/사망 시 재생되는 사운드 세트. */
USTRUCT(BlueprintType)
struct FMACharacterSFXSet
{
	GENERATED_BODY()

	/** 피격 사운드 풀. 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<USoundBase*> Hit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<USoundBase*> Attack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<USoundBase*> Death;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<USoundBase*> Dodge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<USoundBase*> DodgeSuccess;
};

/** 피격/공격/사망 시 재생되는 나이아가라 VFX 세트. */
USTRUCT(BlueprintType)
struct FMACharacterVFXSet
{
	GENERATED_BODY()

	/** 모든 VFX 스케일에 곱해지는 배율. GetActorScale3D()와 함께 사용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	float Scale = 1.f;

	/** 피격 VFX 풀. 피격 위치에 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TArray<TObjectPtr<UNiagaraSystem>> Hit;

	/** 피격 지점 데칼 VFX 풀. 피격 위치에 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TArray<TObjectPtr<UNiagaraSystem>> DecalHit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TArray<TObjectPtr<UNiagaraSystem>> Attack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TArray<TObjectPtr<UNiagaraSystem>> Death;
};

/** RuntimeTag 추가/제거 시 브로드캐스트. 어떤 태그가 변경됐는지 전달. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRuntimeTagChanged, const FGameplayTag, InTag);

/** RuntimeStats 변경 시 브로드캐스트. UI 등에서 구독. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRuntimeStatChanged, const FMAPlayerRuntimeStatSet&, Stats);

/** 플레이어에게 실제 피해가 적용됐을 때 브로드캐스트. 면역/사망 등으로 피해가 적용되지 않은 경우는 호출하지 않는다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnActualDamageTaken, AActor*, DamagedActor, float, Damage, const UDamageType*, DamageType, AController*, InstigatedBy, AActor*, DamageCauser);

/** 플레이어에게 들어온 피해가 면역 태그로 막혔을 때 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnDamageBlocked, AActor*, DamagedActor, float, Damage, const UDamageType*, DamageType, const FGameplayTagContainer&, BlockingTags, AController*, InstigatedBy, AActor*, DamageCauser);

/** State.Immune.Damage.Dodge 태그로 피해를 회피했을 때 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDodgeSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDodgeStarted);

/** 체력이 0 이하가 되어 Dead() 처리가 완료됐을 때 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDead);

/** 플레이어가 적을 처치했을 때 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyKilled);

USTRUCT()
struct FMAPlayerFloatingMessageEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FText Message;

	UPROPERTY()
	FLinearColor Color = FLinearColor::White;
};

UCLASS()
class MOCHIADVANTURE_API AMA_CharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AMA_CharacterBase(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_PlayerMovementComponent* GetMAMovementComponent() const;

	virtual void Tick(float DeltaTime) override;
	virtual void OnRep_PlayerState() override;

	// ── 전투 ──────────────────────────────────────────────────────

	/** CombatComponent를 통해 공격 몽타주 재생을 시도한다. */
	void Attack() const;

	/** 공격 버튼 릴리즈. 차지 중이면 발사 처리. */
	void AttackReleased() const;

	/**
	 * 월드 방향 벡터를 기준으로 현재 Dodge 스킬 실행을 시도한다.
	 * 기존 호출자 호환용이며, 방향은 FMADodgeInputContext로 변환되어 DodgeComponent에 전달된다.
	 */
	void Dodge(FVector DodgeWorldDir);

	void Dodge(const FMADodgeInputContext& InputContext);

	/** 지정 ActiveSkill 슬롯 실행을 시도한다. SlotIndex는 0 기반이다. */
	bool ActivateActiveSkill(int32 SlotIndex, const FMAActiveSkillInputContext& InputContext);

	/** 카메라 쉐이크 재생. PlayerController가 없으면 무시. */
	UFUNCTION(BlueprintCallable, Category = "Vital")
	void ShakeCamera(float ShakeScale = 1.f);

	/** SFXSet.Attack 배열에서 랜덤 사운드를 재생. */
	void PlayAttackSFX() const;

	void PlayDodgeSFX() const;

	void OverrideSFXSet(const FMACharacterSFXSet& InSFXSet);
	void SetSFXSet(const FMACharacterSFXSet& InSFXSet);

	void ApplyMesh(USkeletalMesh* NewMesh, TSubclassOf<UAnimInstance> NewAnimClass = nullptr);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowPlayerMessage(const FText& Message, FLinearColor Color = FLinearColor::White);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowPlayerMessageImmediate(const FText& Message, FLinearColor Color = FLinearColor::White);

	/** 히트스탑 효과. 전역 TimeDilation 감소 후 Duration 뒤 복구. PostProcess 효과도 함께 발동. */
	UFUNCTION(BlueprintCallable, Category = "Vital")
	void PlayHitStop(const float TimeDilation = 0.01f, const float Duration = 0.1f, const float RecoveryDuration = 0.f, const int32 RecoverySteps = 0);

	/** 사망 처리. 현재는 디버그 메시지 출력만 구현됨. */
	UFUNCTION(BlueprintCallable, Category = "State")
	void Dead();

	/**
	 * 현재 체력을 Amount만큼 회복. MaxHealth를 초과하지 않는다.
	 * OnRuntimeStatChanged를 브로드캐스트하므로 HUD가 자동 갱신된다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Vital")
	void Heal(float Amount);

	// ── Getter ────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_CombatComponent* GetMACombatComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_DodgeComponent* GetMADodgeComponent() const { return DodgeComponent.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_ActiveSkillComponent* GetMAActiveSkillComponent() const { return ActiveSkillComponent.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_ComboComponent* GetMAComboComponent() const { return ComboComponent.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_CameraEffectComponent* GetMACameraEffectComponent() const { return CameraEffectComponent.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Components")
	UMA_FootRingComponent* GetFootRingComponent() const { return FootRingComponent; }

	UFUNCTION(BlueprintCallable, Category = "Components")
	AMA_PlayerStateBase* GetMAPlayerState() const;

	UFUNCTION(BlueprintPure, Category = "Vital")
	FORCEINLINE FMAPlayerRuntimeStatSet GetRuntimeStats() const { return RuntimeStats; }

	/** 마우스 커서와 캐릭터 수평면의 교차점. 오토에임 및 Arc 발사 방향 계산에 사용. */
	UFUNCTION(BlueprintPure, Category = "Vital")
	FORCEINLINE FVector GetIntersection() const { return Intersection; }

	/** Intersection을 기본으로 하되, 오토에임 대상이 있으면 해당 대상을 향하는 공격 조준점. */
	UFUNCTION(BlueprintPure, Category = "Vital")
	FVector GetResolvedAttackAimPoint() const;

	// ── 런타임 태그 ───────────────────────────────────────────────

	/** State.CC.* 계열 태그 추가. OnRuntimeTagChanged 브로드캐스트 후 이동/회전 갱신. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddRuntimeTag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddRuntimeTags(FGameplayTagContainer& InTags);

	/** State.CC.* 계열 태그 제거. OnRuntimeTagChanged 브로드캐스트 후 이동/회전 갱신. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemoveRuntimeTag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemoveRuntimeTags(FGameplayTagContainer& InTags);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasRuntimeTag(FGameplayTag InTag) const;

	/** RuntimeTags 또는 PersistentTags 중 하나라도 InTag를 포함하면 true. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasEffectiveTag(FGameplayTag InTag) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAllRuntimeTags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAnyRuntimeTags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	const FGameplayTagContainer& GetRuntimeTags() const;

	// ── 델리게이트 ────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnRuntimeTagChanged OnRuntimeTagChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnRuntimeStatChanged OnRuntimeStatChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnActualDamageTaken OnActualDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnDamageBlocked OnDamageBlocked;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnDodgeSuccess OnDodgeSuccess;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnDodgeStarted OnDodgeStarted;

	UPROPERTY(BlueprintAssignable, Category = "State")
	FOnDead OnDead;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnEnemyKilled OnEnemyKilled;

	USpringArmComponent* GetSpringArm() const { return SpringArm; }
	void SnapCameraLag();
	TSubclassOf<AMA_GhostMeshActor> GetGhostActorClass() const { return GhostActorClass; }

	/** 공격 시 Intersection 위치에 재생할 VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TObjectPtr<UNiagaraSystem> AttackIntersectionVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual")
	FLinearColor HitFlashStartColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual")
	FLinearColor HitFlashEndColor = FLinearColor(1.f, 0.08f, 0.03f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HitFlashMaxAlpha = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual", meta = (ClampMin = "0.0"))
	float HitFlashWhiteDuration = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Visual", meta = (ClampMin = "0.01"))
	float HitFlashFadeDuration = 0.18f;

	/** AI 머티리얼의 플레이어 주변 원형 fade가 참조할 Material Parameter Collection. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|AI Occlusion Fade")
	TObjectPtr<UMaterialParameterCollection> AIOcclusionFadeParameterCollection;

	/** MPC 내 플레이어 월드 위치 Vector 파라미터 이름. XYZ=위치, A=1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|AI Occlusion Fade")
	FName AIOcclusionFadePlayerLocationParameterName = TEXT("PlayerWorldLocation");

	/** MPC 내 카메라 월드 위치 Vector 파라미터 이름. AI 머티리얼이 카메라-플레이어 사이 통로 fade를 계산할 때 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|AI Occlusion Fade")
	FName AIOcclusionFadeCameraLocationParameterName = TEXT("PlayerCameraWorldLocation");

	/** MPC 내 활성화 Scalar 파라미터 이름. 플레이어 Tick 중 1, EndPlay에서 0으로 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|AI Occlusion Fade")
	FName AIOcclusionFadeActiveParameterName = TEXT("PlayerProximityFadeActive");

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION()
	void SetIntersection(const FVector& Value);

	/** 오토에임 탐색 반경 (cm). 이 범위 내 적만 오토에임 대상 후보. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital")
	float AimAssistRange = 600.f;

	/** 오토에임 허용 원뿔 반각(도). 조준 방향에서 이 각도를 벗어난 적은 제외. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital")
	float AimAssistConeHalfAngleDeg = 50.f;

	/** 피격 리액션 몽타주. TakeDamage 후 생존 중이면 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage")
	UAnimMontage* HitReactMontage;

	/** 일반 피격 시 전역 TimeDilation 목표값. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DamageHitStopTimeDilation = 0.01f;

	/** 일반 피격 시 HitStop 유지 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DamageHitStopDuration = 0.06f;

	/** 일반 피격 후 TimeDilation 복구 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DamageHitStopRecoveryDuration = 0.1f;

	/** 일반 피격 후 TimeDilation 단계별 복구 횟수. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0"))
	int32 DamageHitStopRecoverySteps = 5;

	/** Dodge 성공 시 전역 TimeDilation 목표값. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DodgeSuccessHitStopTimeDilation = 0.35f;

	/** Dodge 성공 시 HitStop 유지 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DodgeSuccessHitStopDuration = 0.05f;

	/** Dodge 성공 후 TimeDilation 복구 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0.0"))
	float DodgeSuccessHitStopRecoveryDuration = 0.35f;

	/** Dodge 성공 후 TimeDilation 단계별 복구 횟수. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vital|HitStop", meta = (ClampMin = "0"))
	int32 DodgeSuccessHitStopRecoverySteps = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	FMACharacterSFXSet SFXSet;

	/** 회피 성공 시 액터 위치에 랜덤 재생할 VFX 풀. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TArray<TObjectPtr<UNiagaraSystem>> DodgeSuccessVFX;


	/** 회피 성공 시 스폰할 Ghost 잔상 액터 클래스. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	TSubclassOf<AMA_GhostMeshActor> GhostActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge|Message")
	FText DodgeSuccessMessage = FText::FromString(TEXT("Dodge Success"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge|Message")
	FLinearColor DodgeSuccessMessageColor = FLinearColor::White;

	/** Ghost 간 스폰 간격(초). 몽타주 재생 시간과 이 값으로 총 개수가 자동 결정됨. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	float GhostInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FMACharacterVFXSet VFXSet;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UMA_PlayerFloatingMessageWidget> PlayerMessageWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (ClampMin = "0.01"))
	float PlayerMessageInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	float PlayerMessageZOffset = 20.f;

	/** 현재 체력, 스킬 쿨타임 등 매 프레임 변할 수 있는 수치. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RuntimeStats")
	FMAPlayerRuntimeStatSet RuntimeStats;

	/** State.CC.* 계열 현재 상태 태그 컨테이너. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Tags")
	FGameplayTagContainer RuntimeTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Tags")
	TMap<FGameplayTag, int32> RuntimeTagCounts;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class USpringArmComponent> SpringArm;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, Category = "Projectile")
	TSubclassOf<class AMA_ProjectileBase> Projectile;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_CombatComponent> CombatComponent;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_DodgeComponent> DodgeComponent;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_ActiveSkillComponent> ActiveSkillComponent;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_ComboComponent> ComboComponent;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_PostProcessComponent> PostProcessComponent;

	UPROPERTY(EditAnywhere, Category = "Components")
	TObjectPtr<class UMA_CameraEffectComponent> CameraEffectComponent;

	/** 쿼터뷰 기준 고정 회전의 AudioListener 위치 컴포넌트. AbsoluteRotation=true로 캐릭터 회전에 영향받지 않는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> AudioListenerComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "VFX|Foot Ring")
	TObjectPtr<UMA_FootRingComponent> FootRingComponent;

private:
	void BindDelegates();
	void SetRuntimeStats(FMAPlayerRuntimeStatSet InStats);
	void HandleAutoAimSettingChanged(bool bEnabled);

	UFUNCTION()
	void HandleEnemyKilled();

	/** 마우스 위치를 수평면에 투영해 Intersection을 갱신하고, 캐릭터를 해당 방향으로 회전. */
	void SetRotationByIntersection(float DeltaTime);

	/**
	 * 오토에임 최적 대상 탐색.
	 * AimAssistRange 구체 오버랩 → IMA_AimTargetInterface 구현체 필터
	 * → AimAssistConeHalfAngleDeg 이내 → Dot 최대값 반환.
	 */
	AActor* FindBestAimTarget() const;

	void RefreshMovementByRuntimeTags();
	void RefreshRotateByRuntimeTags();

	void SpawnDodgeGhost(float EffectiveDuration);
	void SpawnSingleGhost();
	void SpawnDodgeSuccessGhost();
	void InitializeHitFlashMaterials();
	void TriggerHitFlash();
	void UpdateHitAlpha(float DeltaTime);
	void UpdateAIOcclusionFadeParameters() const;
	void SetAIOcclusionFadeActive(float ActiveValue) const;
	void PlayRandomSFX(const TArray<USoundBase*>& SFXArray) const;
	void PlayRandomVFX(const TArray<TObjectPtr<UNiagaraSystem>>& VFXArray, const FVector& Location, const FRotator& Rotation) const;
	void ProcessNextPlayerMessage();
	void SpawnPlayerMessageWidget(const FMAPlayerFloatingMessageEntry& MessageEntry);

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats);

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void HandleRuntimeTagChanged(const FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void HandleRuntimeStatsChanged(const FMAPlayerRuntimeStatSet& InRuntimeStats);

	/** 마우스 커서와 캐릭터 수평면의 교차점. Tick마다 갱신. */
	UPROPERTY(VisibleAnywhere, Category = "Vital")
	FVector Intersection = FVector::ZeroVector;

	bool bAutoAimEnabled = true;

	FTimerHandle GhostSpawnTimerHandle;
	int32 GhostSpawnRemaining = 0;

	FTimerHandle PlayerMessageTimerHandle;
	TArray<FMAPlayerFloatingMessageEntry> PlayerMessageQueue;
	bool bProcessingPlayerMessageQueue = false;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	UPROPERTY()
	float CurrentHitFlashAlpha = 0.f;

	UPROPERTY()
	float HitFlashElapsed = 0.f;

};
