#include "Player/Dodge/MA_DodgeSkill.h"

#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

bool UMA_DodgeSkill::CanActivate(const AMA_CharacterBase* Character, const UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext) const
{
	return Character != nullptr;
}

bool UMA_DodgeSkill::Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext)
{
	return false;
}

float UMA_DodgeSkill::ComputeMaxSpeedDistanceScale(const AMA_CharacterBase* Character) const
{
	if (!Character)
	{
		return 1.f;
	}

	const AMA_PlayerStateBase* PS = Character->GetMAPlayerState();
	if (!PS)
	{
		return 1.f;
	}

	const float BaseMaxSpeed = FMath::Max(PS->GetBaseStats().MaxSpeed, KINDA_SMALL_NUMBER);
	return PS->GetFinalStats().MaxSpeed / BaseMaxSpeed;
}

void UMA_DodgeSkill::PlayDodgeSkillSFX(const AMA_CharacterBase* Character) const
{
	if (!Character || DodgeSFX.IsEmpty())
	{
		return;
	}

	USoundBase* Sound = DodgeSFX[FMath::RandRange(0, DodgeSFX.Num() - 1)];
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(Character, Sound, Character->GetActorLocation());
}
