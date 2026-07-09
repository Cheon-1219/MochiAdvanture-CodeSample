#include "Contents/MA_RewardGrantUtils.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_RunSubsystem.h"

namespace MARewardGrantUtils
{
void ApplyRewardPayloadToCharacter(AMA_CharacterBase* Character, const FMA_RewardTokenPayload& Payload, int32 Count)
{
	if (!Character || Count <= 0)
	{
		return;
	}

	AMA_PlayerStateBase* PS = Character->GetMAPlayerState();
	UMA_CombatComponent* CombatComp = Character->GetMACombatComponent();

	// Stat payloads are accumulated inside one reward grant, so FinalScale count stays intuitive.
	// Example: FinalScale -5% x 10 becomes one -50% final modifier, and duplicate rewards still multiply.
	if (PS)
	{
		FMAStatModifier ScaledStatModifier = Payload.StatModifier;
		ScaledStatModifier.MaxHealthAdd *= Count;
		ScaledStatModifier.DamageAdd *= Count;
		ScaledStatModifier.AttackSpeedAdd *= Count;
		ScaledStatModifier.SkillCooldownAdd *= Count;
		ScaledStatModifier.ProjectileSpeedAdd *= Count;
		ScaledStatModifier.RangeAdd *= Count;
		ScaledStatModifier.ProjectileCountAdd *= Count;
		ScaledStatModifier.SpreadAngleAdd *= Count;
		ScaledStatModifier.MaxSpeedAdd *= Count;
		ScaledStatModifier.ProjectileScaleAdd *= Count;
		ScaledStatModifier.PierceAdd *= Count;

		FMAStatScaleModifier ScaledStatScaleModifier = Payload.StatScaleModifier;
		ScaledStatScaleModifier.MaxHealthScale *= Count;
		ScaledStatScaleModifier.DamageScale *= Count;
		ScaledStatScaleModifier.AttackSpeedScale *= Count;
		ScaledStatScaleModifier.SkillCooldownScale *= Count;
		ScaledStatScaleModifier.ProjectileSpeedScale *= Count;
		ScaledStatScaleModifier.RangeScale *= Count;
		ScaledStatScaleModifier.ProjectileCountScale *= Count;
		ScaledStatScaleModifier.SpreadAngleScale *= Count;
		ScaledStatScaleModifier.MaxSpeedScale *= Count;
		ScaledStatScaleModifier.ProjectileScaleScale *= Count;
		ScaledStatScaleModifier.PierceScale *= Count;

		FMAStatScaleModifier ScaledFinalStatScaleModifier = Payload.FinalStatScaleModifier;
		ScaledFinalStatScaleModifier.MaxHealthScale *= Count;
		ScaledFinalStatScaleModifier.DamageScale *= Count;
		ScaledFinalStatScaleModifier.AttackSpeedScale *= Count;
		ScaledFinalStatScaleModifier.SkillCooldownScale *= Count;
		ScaledFinalStatScaleModifier.ProjectileSpeedScale *= Count;
		ScaledFinalStatScaleModifier.RangeScale *= Count;
		ScaledFinalStatScaleModifier.ProjectileCountScale *= Count;
		ScaledFinalStatScaleModifier.SpreadAngleScale *= Count;
		ScaledFinalStatScaleModifier.MaxSpeedScale *= Count;
		ScaledFinalStatScaleModifier.ProjectileScaleScale *= Count;
		ScaledFinalStatScaleModifier.PierceScale *= Count;

		PS->AddStatModifiersWithFinalScale(
			ScaledStatModifier,
			ScaledStatScaleModifier,
			ScaledFinalStatScaleModifier);
	}

	for (int32 ApplyIndex = 0; ApplyIndex < Count; ++ApplyIndex)
	{
		if (Payload.HealAmount > 0.f)
		{
			Character->Heal(Payload.HealAmount);
		}

		if (Payload.MaxHealthHealRatio > 0.f)
		{
			const float MaxHealth = PS ? PS->GetFinalStats().MaxHealth : Character->GetRuntimeStats().MaxHealth;
			Character->Heal(MaxHealth * Payload.MaxHealthHealRatio);
		}

		if (Payload.SoulAmount > 0)
		{
			if (UGameInstance* GI = Character->GetGameInstance())
			{
				if (UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>())
				{
					RunSub->AddSouls(Payload.SoulAmount);
				}
			}
		}

		for (const FRewardGrantData& Grant : Payload.Grants)
		{
			if (PS && !Grant.RemovedTags.IsEmpty())
			{
				PS->RemovePersistentTags(Grant.RemovedTags);
			}

			if (PS && !Grant.GrantedTags.IsEmpty())
			{
				PS->AddPersistentTags(Grant.GrantedTags);
			}

			if (CombatComp && Grant.ProjectileEffectModifier)
			{
				CombatComp->StackEffect(Grant.ProjectileEffectModifier->GetClass(), Grant.ProjectileEffectModifier);
			}

			if (CombatComp && Grant.PassiveEffectModifier)
			{
				CombatComp->StackPassiveEffect(Grant.PassiveEffectModifier->GetClass(), Grant.PassiveEffectModifier);
			}
		}
	}
}
}
