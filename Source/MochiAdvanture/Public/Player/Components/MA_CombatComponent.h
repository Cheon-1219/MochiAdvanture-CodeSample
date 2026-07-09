#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Player/Data/MA_AttackStyleDataAsset.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_CombatComponent.generated.h"

struct FGameplayTag;
class AMA_CharacterBase;
class UNiagaraComponent;
struct FGameplayTagContainer;

/** 투사체가 실제로 발사될 때 (FireProjectile 진입 시) 브로드캐스트. 소환수 등이 구독. */
DECLARE_MULTICAST_DELEGATE(FOnAttackFired);

/** 다음 FireProjectile 1회에만 적용되는 공격 보정값. ActiveSkill처럼 실제 공격 경로를 재사용하는 일회성 강화에 사용한다. */
USTRUCT(BlueprintType)
struct FMAProjectileFireOneShotModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	float DamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	float ProjectileSpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	float RangeMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	float ProjectileScaleMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	int32 ProjectileCountAdd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	float SpreadAngleAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Modifier")
	int32 PierceAdd = 0;

	bool IsNeutral() const;
};

/** 평타/차지 공격 흐름을 타지 않는 스킬 전용 투사체 발사 파라미터. */
USTRUCT(BlueprintType)
struct FMASkillProjectileFireParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	TSubclassOf<class AMA_ProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	FName MuzzleSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	FVector AimWorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	bool bUseAimWorldLocation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile", meta = (ClampMin = "1"))
	int32 ProjectileCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile", meta = (ClampMin = "0.0"))
	float SpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	float DamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	float ProjectileSpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	float RangeMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	float ProjectileScaleMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	int32 PierceAdd = 0;

	/** true면 일반 projectile effect 목록을 Params에 싣는다. 평타 패시브 one-shot modifier는 항상 적용하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill Projectile")
	bool bIncludeProjectileEffects = false;
};

/**
 * ResolveAttackStyleFromTags()가 선택한 최종 공격 스타일.
 * AttackStyleDataAsset의 Entries 중 RequiredTags가 모두 충족되고 Priority가 가장 높은 항목.
 */
USTRUCT(BlueprintType)
struct FMAResolvedAttackStyle
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Attack")
	TArray<TObjectPtr<UAnimMontage>> AttackMontages;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Attack")
	UAnimMontage* AttackMontage = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<class AMA_ProjectileBase> ProjectileClass;

	/** true면 마우스 커서 방향으로 조준 (최대 45도 클램프). Arc/SkyLaser 계열에 사용. */
	UPROPERTY(BlueprintReadOnly, Category = "Attack")
	bool bUseMouseTargeting = false;

	/** false면 오토에임(FindBestAimTarget) 비활성. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bUseAimAssist = true;

	/** 기본 데미지에 곱해지는 배율. 스타일별 데미지 보정용. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Attack")
	float TotalDamageModifier = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Charge")
	bool bIsChargeAttack = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Charge")
	FMAChargeSettings ChargeSettings;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_CombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMA_CombatComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintPure, Category = "Combat")
	const FMAResolvedAttackStyle& GetCurrentAttackStyle() const;

	UFUNCTION(BlueprintCallable, Category = "Effects")
	void StackEffect(TSubclassOf<UMA_ProjectileEffect> EffectClass, const UMA_ProjectileEffect* Modifier);

	UFUNCTION(BlueprintCallable, Category = "Effects")
	void StackPassiveEffect(TSubclassOf<UMA_PassiveEffect> EffectClass, const UMA_PassiveEffect* Modifier);

	UFUNCTION(BlueprintCallable, Category = "Effects")
	void DeactivateAllPassiveEffects();

	const TArray<TObjectPtr<UMA_ProjectileEffect>>& GetActiveProjectileEffects() const { return ActiveEffects; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	UAnimMontage* GetCurrentAttackMontage() const;

	/**
	 * 공격 시도. State.CC.CantAttack 태그가 있거나 차지 스타일이면 즉시 false 반환.
	 * 성공 시 몽타주 재생 (PlayRate = AttackSpeed).
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryStartAttack();

	/** 차지 시작 시도. Triggered 반복 입력에서 호출되며, 몽타주 가드로 중복 시작을 막는다. */
	void TryStartCharge();

	/** 버튼 릴리즈. 차지 중이면 발사 처리. */
	void TryReleaseCharge();

	/** 투사체가 실제로 발사될 때 브로드캐스트. 소환수 등 외부 시스템이 구독해 연동 공격에 사용. */
	FOnAttackFired OnAttackFired;

	/**
	 * AnimNotify_FireProjectile에서 소켓 이름과 함께 호출.
	 * ProjectileClass에 따라 투사체를 스폰. 마우스 조준은 bUseMouseTargeting으로 제어.
	 */
	void FireProjectile(FName InMuzzleSocketName = NAME_None);

	/**
	 * DodgeSkill 등 평타가 아닌 스킬에서 직접 투사체를 발사한다.
	 * OnAttackFired, 공격 SFX, PassiveEffect::ModifyProjectileOnFire는 호출하지 않는다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Skill")
	bool FireSkillProjectile(const FMASkillProjectileFireParams& FireParams);

	UFUNCTION(BlueprintCallable, Category = "Combat|Skill")
	void SetNextProjectileFireModifier(const FMAProjectileFireOneShotModifier& Modifier);

	UFUNCTION(BlueprintCallable, Category = "Combat|Skill")
	void ClearNextProjectileFireModifier();

protected:
	/** 공격 스타일 정의 에셋. Priority가 높고 RequiredTags가 충족된 항목이 선택됨. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<class UMA_AttackStyleDataAsset> AttackStyleData;

	/** 현재 적용 중인 공격 스타일. OnPersistentTagsChanged 시 재계산. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	FMAResolvedAttackStyle CurrentAttackStyle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	class AMA_PlayerStateBase* PlayerState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	class AMA_CharacterBase* Character;

	AMA_PlayerStateBase* GetMAPlayerState() const;
	AMA_CharacterBase* GetOwnerCharacter() const;

	/** PersistentTags 변경 시 호출. AttackStyleData를 순회해 가장 높은 Priority 항목 선택. */
	void ResolveAttackStyleFromTags(const FGameplayTag InTag = FGameplayTag(), bool bAdded = false);

private:
	void BindDelegates();
	void RebuildActiveEffects();
	void RebuildActivePassiveEffects();

	/**
	 * Legacy fallback. true이면 PersistentTags 변경 시 Registry를 보고 Effect를 자동 생성/제거한다.
	 * 신규 Reward/Set 효과는 RewardTokenPayload의 EffectModifier 직접 스택을 사용한다.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Effects|Legacy")
	bool bEnableLegacyEffectRegistry = false;

	UPROPERTY(EditDefaultsOnly, Category = "Effects|Legacy", meta = (EditCondition = "bEnableLegacyEffectRegistry"))
	TObjectPtr<class UMA_ProjectileEffectRegistryDataAsset> ProjectileEffectRegistry;

	UPROPERTY(EditDefaultsOnly, Category = "Effects|Legacy", meta = (EditCondition = "bEnableLegacyEffectRegistry"))
	TObjectPtr<class UMA_PassiveEffectRegistryDataAsset> PassiveEffectRegistry;

	UPROPERTY()
	TArray<TObjectPtr<UMA_ProjectileEffect>> ActiveEffects;

	UPROPERTY()
	TArray<TObjectPtr<UMA_PassiveEffect>> ActivePassiveEffects;

	UPROPERTY(Transient)
	FMAProjectileFireOneShotModifier PendingProjectileFireModifier;

	UPROPERTY(Transient)
	bool bHasPendingProjectileFireModifier = false;

	FMAProjectileInitParams BuildBaseProjectileParams() const;
	FMAProjectileInitParams BuildChargeProjectileParams(float ChargeRatio) const;
	void ApplyPendingProjectileFireModifier(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle);
	void ApplyOneShotPassiveProjectileModifiers(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle);
	void CollectPassiveProjectileVolleySlots(const FMAAdditionalProjectileFireContext& Context, TArray<FMAProjectileVolleySlot>& OutSlots, float& SpreadAngle);
	void NotifyPassiveProjectileFireCompleted(const FMAAdditionalProjectileFireContext& Context);
	AMA_ProjectileBase* SpawnProjectileAt(const FTransform& SpawnTransform, const FMAProjectileInitParams& Params) const;
	AMA_ProjectileBase* SpawnProjectileAt(TSubclassOf<AMA_ProjectileBase> ProjectileClass, const FTransform& SpawnTransform, const FMAProjectileInitParams& Params) const;

	/** AttackMontage를 AttackSpeed PlayRate로 재생. BlendIn은 몽타주 에셋 값을 사용하고, BlendOut은 AttackSpeed 비율로 적용. 실패 시 false 반환. */
	bool PlayAttackMontage(UAnimMontage* Montage) const;

	void ExecuteChargeRelease();
	float ComputeMaxChargeTime() const;
	void RefreshComponentTick();
	bool IsChargeMontageActive() const;
	void StartChargeVFX();
	void UpdateChargeVFX(float ChargeRatio) const;
	void StopChargeVFX();

	// ── 차지 공격 런타임 상태 ──────────────────────────────────────

	float ChargeElapsedTime = 0.f;
	bool bWantsToFireCharge = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveChargeMontage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> ActiveChargeVFXComp = nullptr;

	/** ExecuteChargeRelease에서 설정. FireProjectile 호출 시 소비되어 차지 파라미터 적용. */
	float PendingChargeRatio = 0.f;
};
