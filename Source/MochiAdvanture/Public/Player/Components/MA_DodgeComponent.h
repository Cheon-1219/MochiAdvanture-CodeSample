#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "Player/Dodge/MA_DodgeTypes.h"
#include "MA_DodgeComponent.generated.h"

class AMA_CharacterBase;
class AMA_PlayerStateBase;
class UMA_DodgeSkillDataAsset;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMADodgeSkillChanged, UMA_DodgeSkill*, NewDodgeSkill);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMADodgeCooldownStarted, float, CooldownDuration, float, ReadyTime);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_DodgeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMA_DodgeComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Dodge")
	bool TryStartDodge(const FMADodgeInputContext& InputContext);

	UFUNCTION(BlueprintPure, Category = "Dodge")
	float GetRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Dodge")
	float GetCurrentCooldownDuration() const { return CurrentCooldownDuration; }

	UFUNCTION(BlueprintPure, Category = "Dodge")
	float GetCooldownPercent() const;

	UFUNCTION(BlueprintPure, Category = "Dodge")
	UMA_DodgeSkill* GetCurrentDodgeSkill() const { return CurrentDodgeSkill.Get(); }

	TSoftObjectPtr<UTexture2D> GetCurrentSkillIcon() const;

	UPROPERTY(BlueprintAssignable, Category = "Dodge")
	FMADodgeSkillChanged OnDodgeSkillChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dodge")
	FMADodgeCooldownStarted OnDodgeCooldownStarted;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	TObjectPtr<UMA_DodgeSkillDataAsset> DodgeSkillData;

	/** DodgeSkillData가 없거나 매칭 Entry가 없을 때 기존 구르기 호환을 위해 사용할 fallback 스킬. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	TSubclassOf<UMA_DodgeSkill> FallbackRollSkillClass;

private:
	UPROPERTY(VisibleAnywhere, Category = "Dodge")
	TObjectPtr<AMA_CharacterBase> Character;

	UPROPERTY(VisibleAnywhere, Category = "Dodge")
	TObjectPtr<AMA_PlayerStateBase> PlayerState;

	UPROPERTY()
	TObjectPtr<UMA_DodgeSkill> CurrentDodgeSkill;

	UPROPERTY()
	TSubclassOf<UMA_DodgeSkill> CurrentDodgeSkillClass;

	float NextDodgeReadyTime = 0.f;
	float CurrentCooldownDuration = 0.f;

	AMA_PlayerStateBase* GetMAPlayerState() const;
	AMA_CharacterBase* GetOwnerCharacter() const;
	void BindDelegates();
	void ResolveDodgeSkillFromTags(const FGameplayTag InTag = FGameplayTag(), bool bAdded = false);
	TSubclassOf<UMA_DodgeSkill> ResolveDodgeSkillClassFromData() const;
	TSubclassOf<UMA_DodgeSkill> ResolveFallbackDodgeSkillClass() const;
	void EnsureDodgeSkillInstance(TSubclassOf<UMA_DodgeSkill> SkillClass);
	float GetCurrentDodgeCooldown() const;
};
