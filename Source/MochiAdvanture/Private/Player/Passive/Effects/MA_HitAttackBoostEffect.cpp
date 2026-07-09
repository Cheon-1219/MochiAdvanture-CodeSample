#include "Player/Passive/Effects/MA_HitAttackBoostEffect.h"

#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "TimerManager.h"

void UMA_HitAttackBoostEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_HitAttackBoostEffect::OnCharacterTakeDamage);
}

void UMA_HitAttackBoostEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_HitAttackBoostEffect::OnCharacterTakeDamage);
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

void UMA_HitAttackBoostEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_HitAttackBoostEffect* Other = Cast<UMA_HitAttackBoostEffect>(Stack);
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
	MaxWaitDuration                      += Other->MaxWaitDuration;

	if (Other->BoostVFX)
	{
		BoostVFX = Other->BoostVFX;
	}

	BoostVFXOffset = Other->BoostVFXOffset;
	BoostVFXScale += Other->BoostVFXScale;
	if (ActiveVFXComp)
	{
		ApplyScaleToNiagaraComponent(ActiveVFXComp, BoostVFX, BoostVFXScale);
	}

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_HitAttackBoostEffect::OnCharacterTakeDamage(AActor* DamagedActor, float Damage,
                                                     const UDamageType* DamageType,
                                                     AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || !CachedCharacter) return;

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
			BoostTimerHandle, this, &UMA_HitAttackBoostEffect::ExpireBoost, MaxWaitDuration, false
		);
	}
}

void UMA_HitAttackBoostEffect::ActivateBoost()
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
			BoostVFX,
			CachedCharacter->GetRootComponent(),
			NAME_None,
			BoostVFXOffset,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			false
		);

		if (ActiveVFXComp)
		{
			ApplyScaleToNiagaraComponent(ActiveVFXComp, BoostVFX, BoostVFXScale);
		}
	}
}

void UMA_HitAttackBoostEffect::ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	ConsumeBoost(Params, ProjectileCount, SpreadAngle);
}

bool UMA_HitAttackBoostEffect::ConsumeBoost(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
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

void UMA_HitAttackBoostEffect::ExpireBoost()
{
	if (!bIsBoostActive) return;

	bIsBoostActive = false;

	if (CachedCharacter && CachedCharacter->GetWorld())
	{
		CachedCharacter->GetWorld()->GetTimerManager().ClearTimer(BoostTimerHandle);
	}

	DeactivateAndDestroyNiagaraComponent(ActiveVFXComp);
	StopBoostOverlay(CachedCharacter, GetBoostOverlayKey());
}
