#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/PlayerState.h"
#include "MA_PlayerStateBase.generated.h"

class UDamageType;

/**
 * 플레이어의 기본 수치(스탯)와 영속 태그를 관리한다.
 * State.CC.* 계열 런타임 태그는 AMA_CharacterBase가 담당하며,
 * 아이템·버프 등 영속 정보는 모두 이 클래스에서 관리한다.
 */

/** FMAPlayerStatSet / FMAStatModifier에서 다루는 플레이어 스탯 종류. */
UENUM(BlueprintType)
enum class EMA_PlayerStatType : uint8
{
	MaxHealth           UMETA(DisplayName = "Max Health"),
	Damage              UMETA(DisplayName = "Damage"),
	AttackSpeed         UMETA(DisplayName = "Attack Speed"),
	ProjectileSpeed     UMETA(DisplayName = "Projectile Speed"),
	Range               UMETA(DisplayName = "Range"),
	ProjectileCount     UMETA(DisplayName = "Projectile Count"),
	SpreadAngle         UMETA(DisplayName = "Spread Angle"),
	MaxSpeed            UMETA(DisplayName = "Move Speed"),
	ProjectileScale     UMETA(DisplayName = "Projectile Scale"),
	Pierce              UMETA(DisplayName = "Pierce"),
	SkillCooldown       UMETA(DisplayName = "Skill Cooldown"),
};

/** 스탯 수치 한 세트. BaseStats / PreClampStats / FinalStats 세 용도로 사용. */
USTRUCT(BlueprintType)
struct FMAPlayerStatSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Damage = 10.f;

	/** 공격 속도. 몽타주 PlayRate 및 BlendTime 계산에 직접 사용됨. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackSpeed = 1.f;

	/** 스킬 쿨타임 효율 배율. 실제 쿨타임 = Skill BaseCooldown / SkillCooldown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SkillCooldown = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileSpeed = 1000.f;

	/** 투사체 최대 비행 거리 (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Range = 1000.f;

	/** 동시에 발사되는 투사체 수. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 ProjectileCount = 1;

	/** 다중 투사체 발사 시 좌우 퍼짐 각도 합계 (도). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SpreadAngle = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxSpeed = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileScale = 1.f;

	/** 투사체가 관통할 수 있는 적의 수. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Pierce = 1;
};

/** 아이템·버프가 스탯에 더하는 증가량. RecalculateFinalStats에서 PreClampStats에 누적 후 비워진다. */
USTRUCT(BlueprintType)
struct FMAStatModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealthAdd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float DamageAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackSpeedAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SkillCooldownAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileSpeedAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float RangeAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 ProjectileCountAdd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SpreadAngleAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxSpeedAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileScaleAdd = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 PierceAdd = 0;
};

/** PreClampStats 기준 배율로 스탯을 증가시키는 수정자. 0이면 해당 스탯에 영향 없음. */
USTRUCT(BlueprintType)
struct FMAStatScaleModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealthScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float DamageScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackSpeedScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SkillCooldownScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileSpeedScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float RangeScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileCountScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SpreadAngleScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxSpeedScale = 0.f;

	/** FMAPlayerStatSet::ProjectileScale(투사체 크기) 배율. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ProjectileScaleScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float PierceScale = 0.f;
};

/** UI 표시용 최종 배율. 1.2는 +20% 배율을 의미한다. */
USTRUCT(BlueprintType)
struct FMAStatScaleMultiplierSet
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float Damage = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float AttackSpeed = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float SkillCooldown = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ProjectileSpeed = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float Range = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ProjectileCount = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float SpreadAngle = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float MaxSpeed = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ProjectileScale = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float Pierce = 1.f;
};

/** FinalStats 재계산 완료 시 브로드캐스트. CharacterBase·CombatComponent·HUD에서 구독. */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnFinalStatChanged, const FMAPlayerStatSet&);

/** 영속 태그 추가/제거 시 브로드캐스트. (태그, 추가 여부) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPersistentTagsChanged, const FGameplayTag, bool);

USTRUCT(BlueprintType)
struct FMA_DamageTypeScaleModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Type")
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 0.5는 해당 DamageType 피해 +50%를 의미한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Type")
	float DamageScale = 0.f;
};

UCLASS()
class MOCHIADVANTURE_API AMA_PlayerStateBase : public APlayerState
{
	GENERATED_BODY()

public:
	AMA_PlayerStateBase();

	virtual void BeginPlay() override;

	// ── 영속 태그 ─────────────────────────────────────────────────
	// Attack.Color.*, Attack.Effect.* 등 아이템으로 부여되는 태그.
	// State.CC.* 런타임 태그는 AMA_CharacterBase에서 별도 관리.

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddPersistentTag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void AddPersistentTags(const FGameplayTagContainer& InTags);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemovePersistentTag(FGameplayTag InTag);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	void RemovePersistentTags(const FGameplayTagContainer& InTags);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasPersistentTag(FGameplayTag InTag) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAllPersistentTags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	bool HasAnyPersistentTags(const FGameplayTagContainer& InTags) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Tags")
	const FGameplayTagContainer& GetPersistentTags() const;

	// ── 스탯 ──────────────────────────────────────────────────────

	/** 수정자 추가 후 FinalStats 즉시 재계산. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void AddStatModifier(const FMAStatModifier& Modifier);

	/** 배율 수정자 추가 후 현재 PreClampStats 전체에 모든 배율을 다시 적용해 FinalStats 즉시 재계산. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void AddStatScaleModifier(const FMAStatScaleModifier& Modifier);

	/** 최종 배율 수정자 추가 후 FinalStats 즉시 재계산. 각 수정자는 합산하지 않고 서로 곱해진다. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void AddFinalStatScaleModifier(const FMAStatScaleModifier& Modifier);

	/** Combo 시스템 전용 최종 배율. MaxHealth, ProjectileCount, SpreadAngle, Pierce에는 적용하지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void SetComboFinalStatScale(float Scale);

	/** 고정값/배율 수정자를 함께 추가 후 FinalStats 한 번만 재계산. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void AddStatModifiers(const FMAStatModifier& Modifier, const FMAStatScaleModifier& ScaleModifier);

	/** 고정값/합산 배율/최종 곱 배율 수정자를 함께 추가 후 FinalStats 한 번만 재계산. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void AddStatModifiersWithFinalScale(
		const FMAStatModifier& Modifier,
		const FMAStatScaleModifier& ScaleModifier,
		const FMAStatScaleModifier& FinalScaleModifier);

	/** 모든 수정자 제거 후 FinalStats 재계산. PreClampStats는 초기화하지 않음(설계 의도). */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void ClearAllStatModifier();

	/**
	 * PendingModifier를 PreClampStats에 누적 후 초기화하고, 저장된 StatScaleModifiers를 적용해 FinalStats 갱신.
	 * PreClampStats를 초기화하지 않는 것은 버그가 아님 — 원시값 누적 보존이 목적.
	 */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	void RecalculateFinalStats();

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	const FMAPlayerStatSet& GetBaseStats() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	const FMAPlayerStatSet& GetFinalStats() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	const FMAStatModifier& GetPendingModifier() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	const FMAPlayerStatSet& GetPreClampStats() const;

	/** 저장된 StatScaleModifiers를 합산해 만든 최종 배율. 0.2 scale은 1.2로 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	FMAStatScaleMultiplierSet GetStatScaleMultipliers() const;

	/** 저장된 최종 배율 수정자를 곱해 만든 최종 배율. 0.1 scale 두 개는 1.21로 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "PlayerState|Stats")
	FMAStatScaleMultiplierSet GetFinalStatScaleMultipliers() const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Damage Type")
	void AddDamageTypeScaleModifier(const FMA_DamageTypeScaleModifier& Modifier);

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Damage Type")
	float GetDamageTypeScaleMultiplier(TSubclassOf<UDamageType> DamageTypeClass) const;

	UFUNCTION(BlueprintCallable, Category = "PlayerState|Damage Type")
	float ApplyDamageTypeScale(float Damage, TSubclassOf<UDamageType> DamageTypeClass) const;

	/** Attack.Color.* 태그 조합에 따라 선택된 최종 머터리얼. */
	UFUNCTION(BlueprintPure, Category = "PlayerState|Stats")
	UMaterialInterface* GetFinalColor() const;

	FOnFinalStatChanged OnFinalStatsChanged;
	FOnPersistentTagsChanged OnPersistentTagsChanged;

protected:
	/** 에디터에서 설정하는 기본 수치. 게임 중 변경되지 않음. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FMAPlayerStatSet BaseStats;

	/**
	 * 클램프 전 누적 수치. StatModifier 적용 결과를 보존한다.
	 * BeginPlay에서 BaseStats로 초기화되며, RecalculateFinalStats 호출마다 누적된다.
	 * 초기화를 생략하는 것은 의도된 설계 — 클램프 경계를 넘나드는 버프/너프 조합을 올바르게 처리하기 위함.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FMAPlayerStatSet PreClampStats;

	/** ClampStats() 적용 후 실제 사용되는 최종 수치. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FMAPlayerStatSet FinalStats;

	/** Attack.Color.*, Attack.Effect.* 등 아이템이 부여한 영속 태그. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FGameplayTagContainer PersistentTags;

	/** RecalculateFinalStats 호출 전까지 대기 중인 수정자. 재계산 후 초기화된다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FMAStatModifier PendingModifier;

	/** 수령한 배율 수정자 목록. 매 재계산마다 합산 후 PreClampStats 전체에 적용된다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	TArray<FMAStatScaleModifier> StatScaleModifiers;

	/** 수령한 최종 배율 수정자 목록. 합산 배율 적용 후 각 수정자가 곱연산으로 적용된다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	TArray<FMAStatScaleModifier> FinalStatScaleModifiers;

	/** 현재 Combo에 의해 적용 중인 최종 배율. 보상/패시브 modifier 목록과 분리해 매 갱신마다 교체한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	FMAStatScaleModifier ComboFinalStatScaleModifier;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Damage Type")
	TArray<FMA_DamageTypeScaleModifier> DamageTypeScaleModifiers;

	/** 색상 이름(Red, Blue, RedBlue 등) → 머터리얼 맵. 에디터에서 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	TMap<FName, TObjectPtr<UMaterialInterface>> AllColors;

	/** Attack.Color.* 태그 조합으로 선택된 현재 머터리얼. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PlayerState|Stats")
	TObjectPtr<UMaterialInterface> FinalColor;

	/** Red/Blue/Green 태그 비트마스크로 색상 키 결정. (예: Red+Blue → "RedBlue") */
	UFUNCTION()
	FName SelectColor() const;

	/** PersistentTags 변경 후 FinalColor 갱신. */
	UFUNCTION()
	void RefreshColor();

private:
	/** ScaleModifier를 현재 스탯에 적용한다. 현재는 합산된 ScaleModifier를 한 번 적용하는 데 사용한다. */
	FMAPlayerStatSet ApplyStatScaleModifier(FMAPlayerStatSet Stats, const FMAStatScaleModifier& Modifier) const;

	/** MultiplierSet을 현재 스탯에 곱연산으로 적용한다. */
	FMAPlayerStatSet ApplyStatScaleMultipliers(FMAPlayerStatSet Stats, const FMAStatScaleMultiplierSet& Multipliers) const;

	/** 각 스탯을 설계 범위 내로 클램프해 반환. */
	FMAPlayerStatSet ClampStats(FMAPlayerStatSet Stats);
};
