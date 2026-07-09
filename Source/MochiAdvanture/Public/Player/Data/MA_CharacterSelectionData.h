#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Player/MA_CharacterBase.h"
#include "MA_CharacterSelectionData.generated.h"

class UMA_ActiveSkill;

USTRUCT(BlueprintType)
struct FMACharacterActiveSkillLoadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> Slot1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> Slot2;

	TSubclassOf<UMA_ActiveSkill> GetSkillClass(int32 SlotIndex) const
	{
		switch (SlotIndex)
		{
		case 0:
			return Slot1;
		case 1:
			return Slot2;
		default:
			return nullptr;
		}
	}
};

/**
 * Start room character selection data.
 *
 * This is intentionally separate from room rewards. Character selection can be
 * changed multiple times before leaving the Start room, while rewards are
 * cumulative run progression.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_CharacterSelectionData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName CharacterId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Info")
	FMA_RewardItemInfo DisplayInfo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Origin")
	EMA_OriginType OriginType = EMA_OriginType::Tagged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Origin")
	FGameplayTag OriginTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Visual")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Visual")
	TSubclassOf<UAnimInstance> AnimClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|SFX")
	FMACharacterSFXSet SFXSet;

	/** Character-specific flat stats. Avoid scale modifiers here until removal support is added. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Stat")
	FMAStatModifier StatModifier;

	/** Tags granted while this character is selected. Removed when another character is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Tag")
	FGameplayTagContainer PersistentTags;

	/** ActiveSkill slots granted when this character is applied. Empty values leave the corresponding slot empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|ActiveSkill")
	FMACharacterActiveSkillLoadout InitialActiveSkills;

	/** Refill to the selected character's MaxHealth after applying character stats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Stat")
	bool bRefillHealthOnSelect = true;

	UFUNCTION(BlueprintCallable, Category = "Character|ActiveSkill")
	void ApplyActiveSkillLoadoutToPlayer(AMA_CharacterBase* Player) const;

	UFUNCTION(BlueprintPure, Category = "Character|ActiveSkill")
	TSubclassOf<UMA_ActiveSkill> GetInitialActiveSkillClass(int32 SlotIndex) const { return InitialActiveSkills.GetSkillClass(SlotIndex); }
};
