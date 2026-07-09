#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Interface/MA_InteractableInterface.h"
#include "Contents/MA_RewardGrantTypes.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_RoomRewardActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UMA_RewardInfoWidget;
class AMA_CharacterBase;
class UMA_RunSubsystem;
class UMA_RewardTokenPayloadDataAsset;
class UMA_ActiveSkill;

// ──────────────────────────────────────────────────────────────────
//  AMA_RoomRewardActor
//
//  룸 클리어 시 GameMode가 스폰하는 보상 액터.
//  스폰 후 PresentationDuration이 지나면 수령 가능 상태가 된다.
//  CollectReward()를 호출해 보상을 수령한다 (오버랩 자동수령 없음).
//  수령 이후의 진행 처리는 이 액터를 소유/구독하는 시스템이 결정한다.
//
//  [UI 흐름]
//  플레이어가 InfoSphere(반경 InfoSphereRadius) 진입
//    → RewardInfo 내용을 담은 UMA_RewardInfoWidget이 화면에 표시
//  플레이어가 InfoSphere 이탈 or 보상 수령
//    → 위젯 제거
// ──────────────────────────────────────────────────────────────────

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardActorCollected, AMA_RoomRewardActor*, Reward);

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RewardSetTokenGroup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Set Token", meta = (Categories = "Set.Token"))
	TMap<FGameplayTag, int32> SetTokens;
};

UCLASS(Abstract)
class MOCHIADVANTURE_API AMA_RoomRewardActor : public AActor, public IMA_RoomTransitionCleanupInterface, public IMA_InteractableInterface
{
	GENERATED_BODY()

public:
	AMA_RoomRewardActor();

	// 보상 수령. bReadyToCollect 상태일 때만 동작한다.
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void CollectReward(APawn* Collector);

	// 다른 보상이 수령돼 이 액터가 제거될 때 외부 소유자가 호출한다.
	void ExpireReward();

	// Blueprint에서 보상 내용 정의 (아이템 부여, 연출 등)
	UFUNCTION(BlueprintImplementableEvent, Category = "Reward")
	void OnRewardGranted(APawn* Collector);

	// 연출 시간이 끝나 수령 가능 상태가 됐을 때 호출되는 이벤트
	UFUNCTION(BlueprintImplementableEvent, Category = "Reward")
	void OnRewardPresented();

	// 수령되지 않고 룸 전환으로 제거될 때 호출되는 이벤트
	UFUNCTION(BlueprintImplementableEvent, Category = "Reward")
	void OnRewardExpired();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	bool IsCollected() const { return bCollected; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Reward")
	bool IsReadyToCollect() const { return bReadyToCollect; }

	const FMA_RewardItemInfo& GetRewardInfo() const;
	const TMap<FGameplayTag, int32>& GetEffectTokens() const { return EffectTokens; }
	const TMap<FGameplayTag, int32>& GetSetTokens() const { return SetTokens; }
	const TArray<FMA_RewardSetTokenGroup>& GetRandomSetTokenGroups() const { return RandomSetTokenGroups; }
	const UMA_RewardTokenPayloadDataAsset* GetRewardTokenPayloadData() const;
	EMA_RewardItemType GetRewardType() const { return RewardInfo.RewardType; }
	TSubclassOf<UMA_ActiveSkill> GetActiveSkillClass() const { return ActiveSkillClass; }
	TSubclassOf<UMA_RewardInfoWidget> GetRewardInfoWidgetClass() const { return RewardInfoWidgetClass; }
	int32 PickRandomSetTokenGroupIndex() const;
	TMap<FGameplayTag, int32> BuildSetTokensWithRandomGroup(int32 RandomSetTokenGroupIndex) const;
	FMA_RewardItemInfo BuildRewardInfoForTokens(
		const TMap<FGameplayTag, int32>& InEffectTokens,
		const TMap<FGameplayTag, int32>& InSetTokens) const;
	FMA_RewardItemInfo BuildRewardInfoForSetTokens(const TMap<FGameplayTag, int32>& InSetTokens) const;
	void SetResolvedRewardData(
		const TMap<FGameplayTag, int32>& InEffectTokens,
		const TMap<FGameplayTag, int32>& InSetTokens,
		int32 InSelectedRandomSetTokenGroupIndex = INDEX_NONE);

	/** 이 아이템의 InfoSphere 상호작용을 비활성화. ShopSlotActor가 대신 처리할 때 사용. */
	void DisableOwnInteraction();

	/** PresentationDuration 없이 즉시 수령 가능 상태로 전환. */
	void SetReadyImmediately();

	/** ShopSlotActor가 직접 효과를 적용할 때 호출. GrantEffectToCharacter의 public 래퍼. */
	void ApplyEffectsTo(AMA_CharacterBase* Character);

	/** 보상 타입에 맞춰 실제 지급을 시도한다. ActiveSkill 슬롯이 가득 찬 경우 현재 단계에서는 false를 반환한다. */
	bool TryApplyRewardToCharacter(AMA_CharacterBase* Character);

	bool CanApplyRewardToCharacter(AMA_CharacterBase* Character) const;

	/** RunSubsystem에 수령 상태를 기록한다. Origin 보상은 일반 아이콘 누적 대신 Origin 상태로 기록한다. */
	void NotifyRunSubsystemOfCollection(UMA_RunSubsystem* RunSubsystem, TSoftClassPtr<AMA_RoomRewardActor> RewardClass, AMA_CharacterBase* Character) const;

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnRewardActorCollected OnRewardActorCollected;

	UFUNCTION()
	virtual void HandleRoomTransitionCleanup_Implementation() override;

	virtual void OnInteractTriggered_Implementation(AMA_CharacterBase* Player) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void OnInteractHeld(AMA_CharacterBase* Player, float HeldDuration) {}
	void MarkResolvedRewardInfoDirty() { bResolvedRewardInfoDirty = true; }
	void FinishCollectReward(APawn* Collector, bool bRecordRunCollection = true, bool bGrantRewardEvent = true);

	// ── 보상 정보 (에디터 디테일 패널에서 편집) ──────────────────
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Info")
	FMA_RewardItemInfo RewardInfo;

	/** RewardInfo.RewardType이 Active일 때 지급할 ActiveSkill 클래스. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> ActiveSkillClass;

	/** RewardInfo.RewardType이 Active일 때 지급할 ActiveSkill 레벨. 일반 보상은 1로 시작한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill", meta = (ClampMin = "1"))
	int32 ActiveSkillLevel = 1;

	// ── 효과 / 세트 토큰 지급 정보 ────────────────────────────────
	/** Reward Token 태그별 실제 지급 payload를 정의한 데이터 에셋. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward|Payload")
	TSoftObjectPtr<UMA_RewardTokenPayloadDataAsset> RewardTokenPayloadData;

	/** 즉시 효과로 적용할 payload Token. Value가 2이면 해당 payload를 2회 적용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Effect", meta = (Categories = "State.Stat,State.Skill,State.Effect,State.CC,State.Immune,State.Reward,Attack,Set.Tier"))
	TMap<FGameplayTag, int32> EffectTokens;

	/** 세트 효과 누적용 Set Token. 직접 payload를 적용하지 않고 RunSubsystem에 누적한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Set Token", meta = (Categories = "Set.Token"))
	TMap<FGameplayTag, int32> SetTokens;

	/**
	 * 비어 있지 않으면 후보 중 하나를 골라 SetTokens에 합산한다.
	 * 랜덤 속성 세트 보상처럼 수령 시점에 누적 Token 구성이 달라지는 Reward에서 사용한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Set Token")
	TArray<FMA_RewardSetTokenGroup> RandomSetTokenGroups;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Reward|Set Token")
	int32 SelectedRandomSetTokenGroupIndex = INDEX_NONE;

	// ── 기존 직접 지급 정보 (토큰 이전 보상 데이터 호환용) ─────────
	/** 수령 시 PlayerState에 추가할 스탯 증가분. 0인 항목은 무시된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy")
	FMAStatModifier StatModifier;

	/**
	 * 수령 시 PlayerState에 저장되는 배율 스탯 증가분.
	 * 이후 획득하는 StatModifier까지 포함한 PreClampStats 전체에 매 재계산마다 다시 적용된다.
	 * 0인 항목은 무시된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy")
	FMAStatScaleModifier StatScaleModifier;

	/**
	 * 수령 시 PlayerState에 저장되는 최종 배율 스탯 증가분.
	 * StatScaleModifier 적용 이후 각 보상 값이 서로 곱연산으로 적용된다.
	 * 예: DamageScale 0.1 두 개는 1.2, FinalDamageScale 0.1 두 개는 1.1 * 1.1 = 1.21.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy")
	FMAStatScaleModifier FinalStatScaleModifier;

	/**
	 * 수령 시 회복할 체력량. MaxHealth 증가 없이 CurrentHealth만 채운다.
	 * 0이면 체력 회복 없음. StatModifier.MaxHealthAdd와 동시에 설정하면 둘 다 적용된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy", meta = (ClampMin = "0.0"))
	float HealAmount = 0.f;

	/** 수령 시 MaxHealth에 비례해 회복한다. 1.0이면 최대체력만큼 회복. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy", meta = (ClampMin = "0.0"))
	float MaxHealthHealRatio = 0.f;

	/** 수령 시 지급할 Soul 수량. 0이면 지급 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy", meta = (ClampMin = "0"))
	int32 SoulAmount = 0;

	/**
	 * 수령 시 제거/부여할 태그 + 효과 목록.
	 * 태그를 빼는 아이템: RemovedTags만 채운다.
	 * 태그만 주는 아이템: GrantedTags만 채운다.
	 * 효과 수치가 있는 아이템: EffectClass + EffectModifier도 채운다.
	 * 여러 항목을 추가해 한 번에 여러 효과를 부여할 수 있다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Legacy")
	TArray<FRewardGrantData> Grants;

	// ── UI 설정 ───────────────────────────────────────────────────

	// 사용할 위젯 클래스 (BP에서 지정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward|UI")
	TSubclassOf<UMA_RewardInfoWidget> RewardInfoWidgetClass;

	// 정보 UI를 띄울 감지 반경 (CollectSphere 보다 크게 설정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward|UI")
	float InfoSphereRadius = 200.f;

	// ── 컴포넌트 ─────────────────────────────────────────────────
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<USphereComponent> CollectSphere;

	/** 받침 메시. MeshComp의 부모. 블루프린트 타임라인 애니메이션 대상. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<UStaticMeshComponent> BaseMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<UStaticMeshComponent> ItemMeshComp;

	// UI 감지용 구체 (InfoSphereRadius 반경)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<USphereComponent> InfoSphere;

	// 액터 위에 떠 있는 월드 스페이스 위젯
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	TObjectPtr<UWidgetComponent> InfoWidgetComp;

	// ── 상태 ─────────────────────────────────────────────────────
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	bool bCollected = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	bool bReadyToCollect = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward")
	bool bPendingActiveSkillReplacement = false;

private:
	FTimerHandle PresentationTimerHandle;

	// 스폰 후 수령 가능 상태로 전환
	UPROPERTY(EditDefaultsOnly, Category = "Reward")
	float PresentationDuration = 1.f;

	// 현재 InfoSphere 안에 있는 플레이어
	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OverlappingPlayer;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> PendingActiveSkillReplacementPlayer;

	UFUNCTION()
	void OnPresentationFinished();

	UFUNCTION()
	void OnInfoSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnInfoSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void RegisterInitialOverlappingPlayer();
	bool RegisterOverlappingPlayer(AMA_CharacterBase* Player);
	void UnregisterOverlappingPlayer(AMA_CharacterBase* Player);
	void OnPlayerInteract();

	FDelegateHandle InteractDelegateHandle;
	FDelegateHandle InteractHeldDelegateHandle;

	void ShowInfoWidget();
	void HideInfoWidget();
	void OnPlayerInteractHeld(float HeldDuration);

	/** CollectReward에서 호출. RemovedTags 제거, GrantedTags 부여, EffectClass 스택. */
	void GrantEffectToCharacter(AMA_CharacterBase* Character);
	bool GrantActiveSkillToCharacter(AMA_CharacterBase* Character);
	bool ShouldOpenActiveSkillReplacement(AMA_CharacterBase* Character) const;
	bool OpenActiveSkillReplacement(AMA_CharacterBase* Character);
	void HandleActiveSkillReplacementFinished(bool bAccepted, int32 SlotIndex, TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass, int32 ReplacedSkillLevel);
	void ResolveRandomSetTokens();
	const FMA_RewardItemInfo& GetResolvedRewardInfo() const;
	void ApplyActiveSkillDisplayFallback(FMA_RewardItemInfo& InOutRewardInfo) const;
	FText BuildEffectTokenDescription() const;
	FText BuildEffectTokenDescription(const TMap<FGameplayTag, int32>& InEffectTokens) const;
	FText BuildSetTokenDescription() const;
	FText BuildSetTokenDescription(const TMap<FGameplayTag, int32>& InSetTokens) const;
	void ApplyRewardPayloadToCharacter(AMA_CharacterBase* Character, const FMA_RewardTokenPayload& Payload, int32 Count);
	void ApplyEffectTokensToCharacter(AMA_CharacterBase* Character);
	FMA_RewardTokenPayload BuildInverseStatOnlyPayload(const FMA_RewardTokenPayload& Payload) const;
	FMA_RewardTokenPayload BuildLegacyRewardPayload() const;

	mutable FMA_RewardItemInfo CachedResolvedRewardInfo;
	mutable bool bResolvedRewardInfoDirty = true;
};
