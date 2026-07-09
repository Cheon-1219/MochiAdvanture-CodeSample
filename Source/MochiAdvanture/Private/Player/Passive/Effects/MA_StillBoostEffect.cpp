#include "Player/Passive/Effects/MA_StillBoostEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

void UMA_StillBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	StillTimer = 0.f;
}

void UMA_StillBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (bIsBoostActive)
	{
		DeactivateBoost();
	}

	StillTimer = 0.f;
	CachedCharacter = nullptr;
}

void UMA_StillBoostEffect::OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character)
{
	if (!Character) return;

	const bool bIsMoving = Character->GetVelocity().SizeSquared() > StillSpeedThresholdSq;

	if (bIsMoving)
	{
		if (bIsBoostActive)
		{
			DeactivateBoost();
		}
		StillTimer = 0.f;
	}
	else
	{
		if (!bIsBoostActive)
		{
			StillTimer += DeltaTime;
			if (StillTimer >= StillDuration)
			{
				ActivateBoost();
			}
		}
	}
}

void UMA_StillBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_StillBoostEffect* Other = Cast<UMA_StillBoostEffect>(Stack);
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
	StillDuration                        += Other->StillDuration;

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_StillBoostEffect::ActivateBoost()
{
	if (!CachedCharacter || bIsBoostActive) return;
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
			BoostVFX, CachedCharacter->GetMesh(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, false
		);
	}
}

void UMA_StillBoostEffect::DeactivateBoost()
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
