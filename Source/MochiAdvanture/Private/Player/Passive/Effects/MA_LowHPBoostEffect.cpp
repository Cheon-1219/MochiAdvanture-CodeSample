#include "Player/Passive/Effects/MA_LowHPBoostEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

void UMA_LowHPBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnRuntimeStatChanged.AddDynamic(this, &UMA_LowHPBoostEffect::OnRuntimeStatChanged);

	// 이미 HP가 낮은 상태로 패시브가 장착된 경우 즉시 발동
	OnRuntimeStatChanged(Character->GetRuntimeStats());
}

void UMA_LowHPBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnRuntimeStatChanged.RemoveDynamic(this, &UMA_LowHPBoostEffect::OnRuntimeStatChanged);
	}

	if (bIsBoostActive)
	{
		ExpireBoost();
	}

	CachedCharacter = nullptr;
}

void UMA_LowHPBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_LowHPBoostEffect* Other = Cast<UMA_LowHPBoostEffect>(Stack);
	if (!Other) return;

	BoostModifier.DamageAdd              += Other->BoostModifier.DamageAdd;
	BoostModifier.AttackSpeedAdd         += Other->BoostModifier.AttackSpeedAdd;
	BoostModifier.SkillCooldownAdd       += Other->BoostModifier.SkillCooldownAdd;
	BoostModifier.MaxSpeedAdd            += Other->BoostModifier.MaxSpeedAdd;
	BoostModifier.ProjectileSpeedAdd     += Other->BoostModifier.ProjectileSpeedAdd;
	BoostModifier.RangeAdd               += Other->BoostModifier.RangeAdd;
	BoostModifier.ProjectileCountAdd     += Other->BoostModifier.ProjectileCountAdd;
	BoostModifier.SpreadAngleAdd         += Other->BoostModifier.SpreadAngleAdd;
	BoostModifier.MaxHealthAdd           += Other->BoostModifier.MaxHealthAdd;
	BoostModifier.ProjectileScaleAdd     += Other->BoostModifier.ProjectileScaleAdd;
	BoostModifier.PierceAdd              += Other->BoostModifier.PierceAdd;
	LowHPThreshold                       += Other->LowHPThreshold;

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_LowHPBoostEffect::OnRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats)
{
	if (Stats.MaxHealth <= 0.f) return;

	const float Ratio = Stats.CurrentHealth / Stats.MaxHealth;
	const bool bShouldBeActive = (Ratio <= LowHPThreshold);

	if (bShouldBeActive && !bIsBoostActive)
	{
		ActivateBoost();
	}
	else if (!bShouldBeActive && bIsBoostActive)
	{
		ExpireBoost();
	}
}

void UMA_LowHPBoostEffect::ActivateBoost()
{
	if (!CachedCharacter) return;
	AMA_PlayerStateBase* PS = CachedCharacter->GetMAPlayerState();
	if (!PS) return;

	bIsBoostActive = true;

	AppliedModifier = BoostModifier;

	PS->AddStatScaleModifier(BuildScaleModifierFromBoost(AppliedModifier));
	if (HasFlatIntegerModifier(AppliedModifier))
	{
		PS->AddStatModifier(BuildFlatIntegerModifierFromBoost(AppliedModifier, 1));
	}

	if (!BoostActivatedMessage.IsEmpty())
	{
		CachedCharacter->ShowPlayerMessage(BoostActivatedMessage, BoostActivatedMessageColor);
	}

	PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, false);

	if (BoostVFX && !ActiveVFXComp)
	{
		ActiveVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			BoostVFX, CachedCharacter->GetRootComponent(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, false
		);
	}
}

void UMA_LowHPBoostEffect::ExpireBoost()
{
	if (!bIsBoostActive) return;

	bIsBoostActive = false;

	if (CachedCharacter)
	{
		if (AMA_PlayerStateBase* PS = CachedCharacter->GetMAPlayerState())
		{
			PS->AddStatScaleModifier(BuildInverseScaleModifierFromBoost(AppliedModifier));
			if (HasFlatIntegerModifier(AppliedModifier))
			{
				PS->AddStatModifier(BuildFlatIntegerModifierFromBoost(AppliedModifier, -1));
			}
		}
	}

	AppliedModifier = FMAStatModifier{};

	DeactivateAndDestroyNiagaraComponent(ActiveVFXComp);
	StopBoostOverlay(CachedCharacter, GetBoostOverlayKey());
}
