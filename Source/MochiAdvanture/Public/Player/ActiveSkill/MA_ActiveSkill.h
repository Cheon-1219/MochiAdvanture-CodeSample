#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Player/ActiveSkill/MA_ActiveSkillTypes.h"
#include "MA_ActiveSkill.generated.h"

class AMA_CharacterBase;
class UMA_ActiveSkillComponent;
class USoundBase;
class UTexture2D;

/**
 * ActiveSkill 실행 방식의 베이스 클래스.
 * ActiveSkillComponent는 슬롯/쿨타임/장착만 담당하고, 실제 실행은 파생 클래스가 맡는다.
 */
UCLASS(Abstract, Blueprintable)
class MOCHIADVANTURE_API UMA_ActiveSkill : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "ActiveSkill")
	float GetBaseCooldown() const { return BaseCooldown; }

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|Level")
	float GetLevelPowerMultiplier(int32 SkillLevel) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|Level")
	float GetLevelCooldownMultiplier(int32 SkillLevel) const;

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|UI")
	FText GetDisplayName() const { return DisplayName; }

	UFUNCTION(BlueprintPure, Category = "ActiveSkill|UI")
	FText GetDescription() const { return Description; }

	TSoftObjectPtr<UTexture2D> GetIconImage() const { return IconImage; }

	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) const;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext);

protected:
	/** SkillCooldown 효율이 1일 때의 기본 재사용 대기시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill", meta = (ClampMin = "0.0"))
	float BaseCooldown = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|Level",
		meta = (ClampMin = "0.0", ToolTip = "스킬 레벨이 1 오를 때마다 피해량/효과량에 더해질 배율입니다. 0.15이면 Lv.2는 1.15배, Lv.3은 1.30배입니다."))
	float LevelPowerScalePerLevel = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|Level",
		meta = (ClampMin = "0.0", ToolTip = "스킬 레벨이 1 오를 때마다 쿨타임을 줄이는 배율입니다. 0.05이면 Lv.2는 쿨타임 0.95배입니다."))
	float LevelCooldownReductionPerLevel = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|UI")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|UI", meta = (MultiLine = "true"))
	FText Description;

	/** HUD와 보상 UI에 표시할 ActiveSkill 아이콘. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|UI")
	TSoftObjectPtr<UTexture2D> IconImage;

	/** 이 ActiveSkill이 성공적으로 실행될 때 재생할 사운드 풀. 비어 있으면 소리를 재생하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|SFX")
	TArray<TObjectPtr<USoundBase>> ActiveSkillSFX;

	void PlayActiveSkillSFX(const AMA_CharacterBase* Character) const;
};
