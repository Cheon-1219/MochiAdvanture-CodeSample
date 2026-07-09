#include "Player/Passive/Effects/MA_EveryThirdAttackBoostEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"

void UMA_EveryThirdAttackBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	CachedCharacter = Character;
	AttackCount = 0;

	if (FMath::Max(1, AttackInterval) == 1)
	{
		ShowReadyVFX();
	}
}

void UMA_EveryThirdAttackBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	HideReadyVFX();
	CachedCharacter = nullptr;
	AttackCount = 0;
}

void UMA_EveryThirdAttackBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_EveryThirdAttackBoostEffect* Other = Cast<UMA_EveryThirdAttackBoostEffect>(Stack);
	if (!Other) return;

	BoostModifier.DamageAdd              += Other->BoostModifier.DamageAdd;
	BoostModifier.AttackSpeedAdd         += Other->BoostModifier.AttackSpeedAdd;
	BoostModifier.MaxSpeedAdd            += Other->BoostModifier.MaxSpeedAdd;
	BoostModifier.ProjectileSpeedAdd     += Other->BoostModifier.ProjectileSpeedAdd;
	BoostModifier.RangeAdd               += Other->BoostModifier.RangeAdd;
	BoostModifier.ProjectileCountAdd     += Other->BoostModifier.ProjectileCountAdd;
	BoostModifier.SpreadAngleAdd         += Other->BoostModifier.SpreadAngleAdd;
	BoostModifier.MaxHealthAdd           += Other->BoostModifier.MaxHealthAdd;
	BoostModifier.ProjectileScaleAdd     += Other->BoostModifier.ProjectileScaleAdd;
	BoostModifier.PierceAdd              += Other->BoostModifier.PierceAdd;

	if (Other->AttackInterval > 0)
	{
		AttackInterval = Other->AttackInterval;
	}

	if (Other->ReadyVFX)
	{
		ReadyVFX = Other->ReadyVFX;
	}

	ReadyVFXOffset = Other->ReadyVFXOffset;
	ReadyVFXScale = Other->ReadyVFXScale;

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_EveryThirdAttackBoostEffect::ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	const int32 SafeInterval = FMath::Max(1, AttackInterval);
	++AttackCount;

	if (AttackCount < SafeInterval)
	{
		if (AttackCount == SafeInterval - 1)
		{
			ShowReadyVFX();
			if (CachedCharacter && !BoostActivatedMessage.IsEmpty())
			{
				CachedCharacter->ShowPlayerMessageImmediate(BoostActivatedMessage, BoostActivatedMessageColor);
			}
		}
		return;
	}

	AttackCount = 0;
	HideReadyVFX();

	Params.Damage += Params.Damage * BoostModifier.DamageAdd;
	Params.ProjectileSpeed += Params.ProjectileSpeed * BoostModifier.ProjectileSpeedAdd;
	Params.Range += Params.Range * BoostModifier.RangeAdd;
	Params.Scale += Params.Scale * BoostModifier.ProjectileScaleAdd;
	Params.Pierce += BoostModifier.PierceAdd;

	ProjectileCount = FMath::Max(1, ProjectileCount + BoostModifier.ProjectileCountAdd);
	SpreadAngle += SpreadAngle * BoostModifier.SpreadAngleAdd;

	if (SafeInterval == 1)
	{
		ShowReadyVFX();
	}
}

void UMA_EveryThirdAttackBoostEffect::ShowReadyVFX()
{
	if (!CachedCharacter)
	{
		return;
	}

	if (ActiveReadyVFXComp)
	{
		PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, true);
		return;
	}

	if (ReadyVFX)
	{
		ActiveReadyVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			ReadyVFX,
			CachedCharacter->GetRootComponent(),
			NAME_None,
			ReadyVFXOffset,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			false
		);

		if (ActiveReadyVFXComp)
		{
			ApplyScaleToNiagaraComponent(ActiveReadyVFXComp, ReadyVFX, ReadyVFXScale);
		}
	}

	PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, false);
}

void UMA_EveryThirdAttackBoostEffect::HideReadyVFX()
{
	if (ActiveReadyVFXComp)
	{
		DeactivateAndDestroyNiagaraComponent(ActiveReadyVFXComp);
	}

	StopBoostOverlay(CachedCharacter, GetBoostOverlayKey());
}
