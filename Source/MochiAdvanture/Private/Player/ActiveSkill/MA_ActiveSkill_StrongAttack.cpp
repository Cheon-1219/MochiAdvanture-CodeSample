#include "Player/ActiveSkill/MA_ActiveSkill_StrongAttack.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameplayTagContainer.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

bool UMA_ActiveSkill_StrongAttack::CanActivate(
	const AMA_CharacterBase* Character,
	const UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex,
	const FMAActiveSkillInputContext& InputContext) const
{
	if (!Super::CanActivate(Character, ActiveSkillComponent, SlotIndex, InputContext) || AttackMontages.IsEmpty())
	{
		return false;
	}

	const UMA_CombatComponent* CombatComponent = Character ? Character->GetMACombatComponent() : nullptr;
	if (!CombatComponent || !CombatComponent->GetCurrentAttackStyle().ProjectileClass)
	{
		return false;
	}

	if (bFailIfCurrentAttackStyleIsCharge && CombatComponent->GetCurrentAttackStyle().bIsChargeAttack)
	{
		return false;
	}

	static const FGameplayTag CantAttackTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantAttack"));
	return !Character->HasEffectiveTag(CantAttackTag);
}

bool UMA_ActiveSkill_StrongAttack::Activate(
	AMA_CharacterBase* Character,
	UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex,
	const FMAActiveSkillInputContext& InputContext)
{
	if (!CanActivate(Character, ActiveSkillComponent, SlotIndex, InputContext))
	{
		return false;
	}

	UMA_CombatComponent* CombatComponent = Character ? Character->GetMACombatComponent() : nullptr;
	UAnimMontage* Montage = SelectMontage();
	if (!CombatComponent || !Montage)
	{
		return false;
	}

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return false;
	}

	ClearPendingProjectileModifier();

	FMAProjectileFireOneShotModifier ModifiedProjectileModifier = ProjectileModifier;
	const int32 SkillLevel = ActiveSkillComponent ? ActiveSkillComponent->GetSkillLevelInSlot(SlotIndex) : 1;
	ModifiedProjectileModifier.DamageMultiplier *= GetLevelPowerMultiplier(SkillLevel);
	CombatComponent->SetNextProjectileFireModifier(ModifiedProjectileModifier);
	const float PlayedDuration = AnimInstance->Montage_Play(Montage, ResolveMontagePlayRate(Character));
	if (PlayedDuration <= 0.f)
	{
		CombatComponent->ClearNextProjectileFireModifier();
		return false;
	}

	PendingModifierCombatComponent = CombatComponent;
	PendingAnimInstance = AnimInstance;
	PendingModifierMontage = Montage;
	AnimInstance->OnMontageEnded.RemoveDynamic(this, &UMA_ActiveSkill_StrongAttack::HandleMontageEnded);
	AnimInstance->OnMontageEnded.AddDynamic(this, &UMA_ActiveSkill_StrongAttack::HandleMontageEnded);

	PlayActiveSkillSFX(Character);
	return true;
}

void UMA_ActiveSkill_StrongAttack::HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (PendingModifierMontage && Montage != PendingModifierMontage)
	{
		return;
	}

	ClearPendingProjectileModifier();
}

UAnimMontage* UMA_ActiveSkill_StrongAttack::SelectMontage() const
{
	TArray<UAnimMontage*> ValidMontages;
	for (UAnimMontage* Montage : AttackMontages)
	{
		if (Montage)
		{
			ValidMontages.Add(Montage);
		}
	}

	if (ValidMontages.IsEmpty())
	{
		return nullptr;
	}

	return ValidMontages[FMath::RandHelper(ValidMontages.Num())];
}

float UMA_ActiveSkill_StrongAttack::ResolveMontagePlayRate(const AMA_CharacterBase* Character) const
{
	const AMA_PlayerStateBase* PlayerState = Character ? Character->GetMAPlayerState() : nullptr;
	const float AttackSpeed = PlayerState ? PlayerState->GetFinalStats().AttackSpeed : 1.f;
	return FMath::Max(AttackSpeed * MontagePlayRateMultiplier, KINDA_SMALL_NUMBER);
}

void UMA_ActiveSkill_StrongAttack::ClearPendingProjectileModifier()
{
	if (PendingAnimInstance.IsValid())
	{
		PendingAnimInstance->OnMontageEnded.RemoveDynamic(this, &UMA_ActiveSkill_StrongAttack::HandleMontageEnded);
	}

	if (PendingModifierCombatComponent.IsValid())
	{
		PendingModifierCombatComponent->ClearNextProjectileFireModifier();
	}

	PendingModifierCombatComponent.Reset();
	PendingAnimInstance.Reset();
	PendingModifierMontage = nullptr;
}
