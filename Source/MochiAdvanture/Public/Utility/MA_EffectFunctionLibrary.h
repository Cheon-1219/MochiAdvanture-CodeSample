// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Contents/MA_ResolvedReward.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_EffectFunctionLibrary.generated.h"

class AMA_RoomRewardActor;
class AMA_CharacterBase;
class UMA_RunSubsystem;
class UCameraShakeBase;
class UCameraShakeSourceComponent;

UCLASS()
class MOCHIADVANTURE_API UMA_EffectFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// 전역 TimeDilation을 낮추고 Duration 후 자동 복구
	UFUNCTION(BlueprintCallable, Category = "MA|Effects", meta = (WorldContext = "WorldContextObject"))
	static void PlayHitStop(const UObject* WorldContextObject, float TimeDilation = 0.01f, float Duration = 0.06f, float RecoveryDuration = 0.f, int32 RecoverySteps = 0);

	// 플레이어 0번 컨트롤러에 CameraShake 적용
	UFUNCTION(BlueprintCallable, Category = "MA|Effects", meta = (WorldContext = "WorldContextObject"))
	static void ShakeCamera(const UObject* WorldContextObject, TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale = 1.f);

	UFUNCTION(BlueprintCallable, Category = "MA|Effects", meta = (WorldContext = "WorldContextObject"))
	static UCameraShakeBase* StartCameraShake(const UObject* WorldContextObject, TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale = 1.f);

	UFUNCTION(BlueprintCallable, Category = "MA|Effects")
	static void StopCameraShake(UCameraShakeBase* ShakeInstance, bool bImmediately = false);

	UFUNCTION(BlueprintCallable, Category = "MA|Effects", meta = (WorldContext = "WorldContextObject"))
	static void PlayWorldCameraShake(
		const UObject* WorldContextObject,
		TSubclassOf<UCameraShakeBase> ShakeClass,
		FVector Epicenter,
		float InnerRadius = 100.f,
		float OuterRadius = 3000.f,
		float Falloff = 1.f,
		bool bOrientShakeTowardsEpicenter = false);

	UFUNCTION(BlueprintCallable, Category = "MA|Effects", meta = (WorldContext = "WorldContextObject"))
	static UCameraShakeSourceComponent* StartWorldCameraShake(
		const UObject* WorldContextObject,
		TSubclassOf<UCameraShakeBase> ShakeClass,
		FVector Epicenter,
		float InnerRadius = 100.f,
		float OuterRadius = 3000.f,
		float ShakeScale = 1.f,
		bool bUseQuadraticFalloff = false);

	UFUNCTION(BlueprintCallable, Category = "MA|Effects")
	static void StopWorldCameraShake(UCameraShakeSourceComponent* ShakeSource, bool bImmediately = false, float CleanupDelay = 3.f);

	// 배열에서 랜덤 사운드를 선택해 지정 위치에 재생. 배열이 비어있으면 아무것도 하지 않음.
	UFUNCTION(BlueprintCallable, Category = "MA|SFX", meta = (WorldContext = "WorldContextObject"))
	static void PlayRandomSoundAtLocation(const UObject* WorldContextObject, const TArray<USoundBase*>& Sounds, FVector Location, float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f);

	/** StatType과 Amount를 FMAStatModifier로 변환한다. ProjectileCount/Pierce는 Amount를 반올림한다. */
	UFUNCTION(BlueprintPure, Category = "MA|Stats")
	static FMAStatModifier MakePlayerStatModifier(EMA_PlayerStatType StatType, float Amount);

	/** Player의 PlayerState에 StatType/Amount 기반 고정 스탯 증가를 적용한다. */
	UFUNCTION(BlueprintCallable, Category = "MA|Stats")
	static bool ApplyPlayerStatModifier(AMA_CharacterBase* Player, EMA_PlayerStatType StatType, float Amount);

	/**
	 * 현재 RunGameMode가 트리거 대기 중인 웨이브를 시작한다.
	 * 트리거 대기 중인 웨이브가 없으면 false를 반환한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Run|Wave", meta = (WorldContext = "WorldContextObject"))
	static bool TriggerCurrentWave(const UObject* WorldContextObject);

	/**
	 * RewardItemPool에서 해당 Rarity 아이템을 하나 랜덤으로 골라 스폰한다.
	 * 이미 수령한 아이템도 포함해 풀 전체에서 선택한다.
	 * 스폰 실패 시 nullptr 반환.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Reward", meta = (WorldContext = "WorldContextObject"))
	static AMA_RoomRewardActor* SpawnRandomReward(
		const UObject* WorldContextObject,
		EMA_RewardRarity Rarity,
		FTransform SpawnTransform);

	/**
	 * RewardItemPool에서 해당 Rarity 아이템을 하나 랜덤으로 골라 스폰한다.
	 * 중복 불가로 수령되어 Available 후보에서 제외된 아이템은 제외한다.
	 * 스폰 실패 시 nullptr 반환.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Reward", meta = (WorldContext = "WorldContextObject"))
	static AMA_RoomRewardActor* SpawnAvailableReward(
		const UObject* WorldContextObject,
		EMA_RewardRarity Rarity,
		FTransform SpawnTransform);

	/**
	 * RewardItemPool에서 Rarity에 맞는 후보를 골라 스폰한다.
	 * RunSubsystem이 있으면 중복 불가로 수령되어 Available 후보에서 제외된 아이템을 제외한다.
	 * InOutPickedThisRound가 있으면 라운드 내 중복을 방지하고 선택된 클래스를 추가한다.
	 * GameMode / ShopManager에서 사용한다.
	 */
	static AMA_RoomRewardActor* SpawnRewardFromPool(
		const UObject* WorldContextObject,
		EMA_RewardRarity Rarity,
		FTransform SpawnTransform,
		UMA_RunSubsystem* RunSubsystem,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound = nullptr);

	/**
	 * 주어진 클래스를 그대로 스폰한다.
	 * ShopSlotActor처럼 아이템 선택이 이미 완료된 경우에 사용한다.
	 */
	static AMA_RoomRewardActor* SpawnRewardActor(
		const UObject* WorldContextObject,
		TSubclassOf<AMA_RoomRewardActor> RewardClass,
		FTransform SpawnTransform);

	/**
	 * 지정한 보상 클래스를 플레이어에게 즉시 지급한다.
	 * 보상 액터를 상호작용 대상으로 남기지 않고 기존 RoomRewardActor의 효과 적용 경로를 재사용한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool GrantRewardToPlayer(
		AMA_CharacterBase* Player,
		TSubclassOf<AMA_RoomRewardActor> RewardClass,
		FMA_RewardItemInfo& OutRewardInfo);

	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool GrantResolvedRewardToPlayer(
		AMA_CharacterBase* Player,
		const FMA_ResolvedReward& ResolvedReward,
		FMA_RewardItemInfo& OutRewardInfo);

	/**
	 * 보상 효과 적용은 이미 외부에서 끝난 상태로 간주하고, 수령 기록/이벤트만 기존 RewardActor 흐름으로 완료한다.
	 * ActiveSkill 교체 UI처럼 비동기 선택 후 지급을 마무리할 때 사용한다.
	 */
	static bool FinalizeResolvedRewardToPlayer(
		AMA_CharacterBase* Player,
		const FMA_ResolvedReward& ResolvedReward,
		FMA_RewardItemInfo& OutRewardInfo);
	/**
	 * RewardItemPool에서 해당 Rarity의 Available 보상을 골라 플레이어에게 즉시 지급한다.
	 * Heal은 기존 스폰 로직과 동일하게 Available 제외 필터를 적용하지 않는다.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool GrantAvailableRewardToPlayer(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		FMA_RewardItemInfo& OutRewardInfo);

	/**
	 * RewardItemPool에서 해당 Rarity의 Available 보상을 골라 클래스와 정보를 반환한다.
	 * 실제 지급/스폰/수령 기록은 하지 않는다.
	 * Heal은 기존 스폰/지급 로직과 동일하게 Available 제외 필터를 적용하지 않는다.
	 * UI에 먼저 표시한 뒤 같은 랜덤 Token 결과를 지급해야 하면 ResolveAvailableRewardForPlayer를 사용한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool GetAvailableRewardForPlayer(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		TSubclassOf<AMA_RoomRewardActor>& OutRewardClass,
		FMA_RewardItemInfo& OutRewardInfo);

	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool ResolveAvailableRewardForPlayer(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		FMA_ResolvedReward& OutReward);

	UFUNCTION(BlueprintCallable, Category = "MA|Reward")
	static bool ResolveAvailableRewardForPlayerWithSetToken(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		FGameplayTag RequiredSetToken,
		FMA_ResolvedReward& OutReward);

	/**
	 * RewardItemPool에서 해당 Rarity의 Available 보상을 골라 클래스와 정보를 반환한다.
	 * InOutPickedThisRound가 있으면 같은 선택 묶음 안에서 이미 뽑힌 보상을 제외하고,
	 * 성공 시 선택된 클래스를 추가한다.
	 * UI에 먼저 표시한 뒤 같은 랜덤 Token 결과를 지급해야 하면 ResolveAvailableRewardForPlayerExcludingPicked를 사용한다.
	 */
	static bool GetAvailableRewardForPlayerExcludingPicked(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		TSubclassOf<AMA_RoomRewardActor>& OutRewardClass,
		FMA_RewardItemInfo& OutRewardInfo,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound);

	static bool ResolveRewardFromClass(
		TSubclassOf<AMA_RoomRewardActor> RewardClass,
		FMA_ResolvedReward& OutReward,
		EMA_RewardRarity RolledRarity = EMA_RewardRarity::None);

	static bool ResolveAvailableRewardForPlayerExcludingPicked(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		FMA_ResolvedReward& OutReward,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound);

	static bool ResolveAvailableRewardForPlayerWithSetTokenExcludingPicked(
		AMA_CharacterBase* Player,
		EMA_RewardRarity Rarity,
		FGameplayTag RequiredSetToken,
		FMA_ResolvedReward& OutReward,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>* InOutPickedThisRound);

};
