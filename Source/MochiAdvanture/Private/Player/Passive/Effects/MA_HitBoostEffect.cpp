#include "Player/Passive/Effects/MA_HitBoostEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

void UMA_HitBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_HitBoostEffect::OnCharacterTakeDamage);
}

void UMA_HitBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_HitBoostEffect::OnCharacterTakeDamage);
	}

	if (CachedCharacter && CachedCharacter->GetWorld())
	{
		CachedCharacter->GetWorld()->GetTimerManager().ClearTimer(BoostTimerHandle);
	}

	if (bIsBoostActive)
	{
		ExpireBoost();
	}

	CachedCharacter = nullptr;
}

void UMA_HitBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_HitBoostEffect* Other = Cast<UMA_HitBoostEffect>(Stack);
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
	BoostDuration                        += Other->BoostDuration;

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_HitBoostEffect::OnCharacterTakeDamage(AActor* DamagedActor, float Damage,
                                                const UDamageType* DamageType,
                                                AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || !CachedCharacter) return;

	if (bIsBoostActive)
	{
		if (BoostDuration > 0.f)
		{
			CachedCharacter->GetWorld()->GetTimerManager().SetTimer(
				BoostTimerHandle, this, &UMA_HitBoostEffect::ExpireBoost, BoostDuration, false
			);
		}
		PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, true);
	}
	else
	{
		ActivateBoost();
	}
}

void UMA_HitBoostEffect::ActivateBoost()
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
			BoostVFX, CachedCharacter->GetMesh(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, false
		);
	}

	if (BoostDuration > 0.f)
	{
		CachedCharacter->GetWorld()->GetTimerManager().SetTimer(
			BoostTimerHandle, this, &UMA_HitBoostEffect::ExpireBoost, BoostDuration, false
		);
	}
}

void UMA_HitBoostEffect::ExpireBoost()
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
