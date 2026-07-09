#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/ActiveSkill/MA_ActiveSkillTypes.h"
#include "MA_ActiveSkillComponent.generated.h"

class AMA_CharacterBase;
class AMA_PlayerStateBase;
class UTexture2D;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMAActiveSkillSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> SkillClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ActiveSkill")
	TObjectPtr<UMA_ActiveSkill> SkillInstance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ActiveSkill")
	float NextReadyTime = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ActiveSkill")
	float CurrentCooldownDuration = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ActiveSkill", meta = (ClampMin = "1"))
	int32 SkillLevel = 1;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMAActiveSkillSlotChanged, int32, SlotIndex, UMA_ActiveSkill*, NewActiveSkill);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMAActiveSkillCooldownStarted, int32, SlotIndex, float, CooldownDuration, float, ReadyTime);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_ActiveSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 ActiveSkillSlotCount = 2;

	UMA_ActiveSkillComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	int32 GetActiveSkillSlotCount() const { return ActiveSkillSlotCount; }

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool TryActivateSkill(int32 SlotIndex, const FMAActiveSkillInputContext& InputContext);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool EquipSkill(int32 SlotIndex, TSubclassOf<UMA_ActiveSkill> SkillClass, TSubclassOf<UMA_ActiveSkill>& OutPreviousSkillClass);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool EquipSkillWithLevel(int32 SlotIndex, TSubclassOf<UMA_ActiveSkill> SkillClass, int32 SkillLevel,
		TSubclassOf<UMA_ActiveSkill>& OutPreviousSkillClass, int32& OutPreviousSkillLevel);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool EquipSkillToFirstEmptySlot(TSubclassOf<UMA_ActiveSkill> SkillClass);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool EquipSkillToFirstEmptySlotWithLevel(TSubclassOf<UMA_ActiveSkill> SkillClass, int32 SkillLevel);

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	bool HasSkill(TSubclassOf<UMA_ActiveSkill> SkillClass) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	int32 FindSlotWithSkill(TSubclassOf<UMA_ActiveSkill> SkillClass) const;

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill|Upgrade")
	bool AddSkillLevelsByClass(TSubclassOf<UMA_ActiveSkill> SkillClass, int32 LevelDelta = 1);

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	bool IsSlotEmpty(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	int32 FindFirstEmptySlot() const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	UMA_ActiveSkill* GetSkillInSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> GetSkillClassInSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	int32 GetSkillLevelInSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill|Upgrade")
	bool UpgradeSkillInSlot(int32 SlotIndex);

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	float GetRemainingCooldown(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	float GetCurrentCooldownDuration(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	float GetCooldownPercent(int32 SlotIndex) const;

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill")
	bool ResetSkillCooldown(int32 SlotIndex);

	TSoftObjectPtr<UTexture2D> GetSkillIcon(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|Upgrade")
	static int32 GetUpgradeCostForLevel(int32 CurrentLevel);

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|Upgrade")
	static int32 GetInvestedSoulForLevel(int32 SkillLevel);

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|Upgrade")
	static int32 GetRefundSoulForLevel(int32 SkillLevel);

	UPROPERTY(BlueprintAssignable, Category = "ActiveSkill")
	FMAActiveSkillSlotChanged OnActiveSkillSlotChanged;

	UPROPERTY(BlueprintAssignable, Category = "ActiveSkill")
	FMAActiveSkillCooldownStarted OnActiveSkillCooldownStarted;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ActiveSkill")
	TArray<FMAActiveSkillSlot> SkillSlots;

private:
	UPROPERTY(VisibleAnywhere, Category = "ActiveSkill")
	TObjectPtr<AMA_CharacterBase> Character;

	UPROPERTY(VisibleAnywhere, Category = "ActiveSkill")
	TObjectPtr<AMA_PlayerStateBase> PlayerState;

	AMA_CharacterBase* GetOwnerCharacter() const;
	AMA_PlayerStateBase* GetMAPlayerState() const;
	bool IsValidSlotIndex(int32 SlotIndex) const;
	void NormalizeSlotCount();
	void EnsureSkillInstance(int32 SlotIndex);
	float GetCurrentSkillCooldown(int32 SlotIndex) const;
};
