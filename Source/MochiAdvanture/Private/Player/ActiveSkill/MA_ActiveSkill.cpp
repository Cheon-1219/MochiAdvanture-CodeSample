#include "Player/ActiveSkill/MA_ActiveSkill.h"

#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"

bool UMA_ActiveSkill::CanActivate(const AMA_CharacterBase* Character, const UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) const
{
	return Character != nullptr;
}

bool UMA_ActiveSkill::Activate(AMA_CharacterBase* Character, UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex, const FMAActiveSkillInputContext& InputContext)
{
	return false;
}

float UMA_ActiveSkill::GetLevelPowerMultiplier(int32 SkillLevel) const
{
	const int32 ExtraLevel = FMath::Max(0, SkillLevel - 1);
	return FMath::Max(0.f, 1.f + LevelPowerScalePerLevel * ExtraLevel);
}

float UMA_ActiveSkill::GetLevelCooldownMultiplier(int32 SkillLevel) const
{
	const int32 ExtraLevel = FMath::Max(0, SkillLevel - 1);
	return FMath::Max(0.01f, 1.f - LevelCooldownReductionPerLevel * ExtraLevel);
}

void UMA_ActiveSkill::PlayActiveSkillSFX(const AMA_CharacterBase* Character) const
{
	if (!Character || ActiveSkillSFX.IsEmpty())
	{
		return;
	}

	USoundBase* Sound = ActiveSkillSFX[FMath::RandRange(0, ActiveSkillSFX.Num() - 1)];
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(Character, Sound, Character->GetActorLocation());
}
