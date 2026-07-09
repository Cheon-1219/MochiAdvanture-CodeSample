#include "Player/Passive/Effects/MA_DodgeAttackBoostEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"

void UMA_DodgeAttackBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnDodgeStarted.AddDynamic(this, &UMA_DodgeAttackBoostEffect::OnDodgeStarted);
}

void UMA_DodgeAttackBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnDodgeStarted.RemoveDynamic(this, &UMA_DodgeAttackBoostEffect::OnDodgeStarted);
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

void UMA_DodgeAttackBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_DodgeAttackBoostEffect* Other = Cast<UMA_DodgeAttackBoostEffect>(Stack);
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
	MaxWaitDuration                      += Other->MaxWaitDuration;

	if (Other->BoostVFX)
	{
		BoostVFX = Other->BoostVFX;
	}

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_DodgeAttackBoostEffect::OnDodgeStarted()
{
	if (!CachedCharacter) return;

	if (!bIsBoostActive)
	{
		ActivateBoost();
	}
	else
	{
		PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, true);
	}

	if (bIsBoostActive && MaxWaitDuration > 0.f)
	{
		CachedCharacter->GetWorld()->GetTimerManager().SetTimer(
			BoostTimerHandle, this, &UMA_DodgeAttackBoostEffect::ExpireBoost, MaxWaitDuration, false
		);
	}
}

void UMA_DodgeAttackBoostEffect::ActivateBoost()
{
	if (!CachedCharacter) return;

	bIsBoostActive = true;

	if (!BoostActivatedMessage.IsEmpty())
	{
		CachedCharacter->ShowPlayerMessageImmediate(BoostActivatedMessage, BoostActivatedMessageColor);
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

void UMA_DodgeAttackBoostEffect::ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	ConsumeBoost(Params, ProjectileCount, SpreadAngle);
}

bool UMA_DodgeAttackBoostEffect::ConsumeBoost(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	if (!bIsBoostActive)
	{
		return false;
	}

	Params.Damage += Params.Damage * BoostModifier.DamageAdd;
	Params.ProjectileSpeed += Params.ProjectileSpeed * BoostModifier.ProjectileSpeedAdd;
	Params.Range += Params.Range * BoostModifier.RangeAdd;
	Params.Scale += Params.Scale * BoostModifier.ProjectileScaleAdd;
	Params.Pierce += BoostModifier.PierceAdd;

	ProjectileCount = FMath::Max(1, ProjectileCount + BoostModifier.ProjectileCountAdd);
	SpreadAngle += SpreadAngle * BoostModifier.SpreadAngleAdd;

	ExpireBoost();
	return true;
}

void UMA_DodgeAttackBoostEffect::ExpireBoost()
{
	if (!bIsBoostActive) return;

	bIsBoostActive = false;

	if (CachedCharacter)
	{
		if (CachedCharacter->GetWorld())
		{
			CachedCharacter->GetWorld()->GetTimerManager().ClearTimer(BoostTimerHandle);
		}

	}

	DeactivateAndDestroyNiagaraComponent(ActiveVFXComp);
	StopBoostOverlay(CachedCharacter, GetBoostOverlayKey());
}
