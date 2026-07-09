#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Player/Dodge/MA_DodgeTypes.h"
#include "MA_DodgeSkill.generated.h"

class AMA_CharacterBase;
class UMA_DodgeComponent;
class USoundBase;
class UTexture2D;

/**
 * Dodge 실행 방식의 베이스 클래스.
 * DodgeComponent는 공통 가드/쿨타임/선택만 담당하고, 방향 해석과 실제 실행은 파생 클래스가 맡는다.
 */
UCLASS(Abstract, Blueprintable)
class MOCHIADVANTURE_API UMA_DodgeSkill : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Dodge")
	float GetBaseCooldown() const { return BaseCooldown; }

	TSoftObjectPtr<UTexture2D> GetIconImage() const { return IconImage; }

	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) const;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext);

protected:
	/** SkillCooldown 효율이 1일 때의 기본 재사용 대기시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float BaseCooldown = 10.f;

	/** HUD에 표시할 Dodge 스킬 아이콘. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|UI")
	TSoftObjectPtr<UTexture2D> IconImage;

	/** 이 DodgeSkill이 성공적으로 실행될 때 재생할 사운드 풀. 비어 있으면 소리를 재생하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|SFX")
	TArray<TObjectPtr<USoundBase>> DodgeSFX;

	float ComputeMaxSpeedDistanceScale(const AMA_CharacterBase* Character) const;
	void PlayDodgeSkillSFX(const AMA_CharacterBase* Character) const;
};
