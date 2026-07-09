#include "Player/Passive/Effects/MA_HitInvincibilityEffect.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"

UMA_HitInvincibilityEffect::UMA_HitInvincibilityEffect()
{
}

void UMA_HitInvincibilityEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character)
	{
		return;
	}

	CachedCharacter = Character;
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_HitInvincibilityEffect::OnCharacterTakeDamage);
	Character->OnDamageBlocked.AddDynamic(this, &UMA_HitInvincibilityEffect::OnCharacterDamageBlocked);
}

void UMA_HitInvincibilityEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_HitInvincibilityEffect::OnCharacterTakeDamage);
		Character->OnDamageBlocked.RemoveDynamic(this, &UMA_HitInvincibilityEffect::OnCharacterDamageBlocked);
	}

	if (CachedCharacter)
	{
		CachedCharacter->GetWorldTimerManager().ClearTimer(InvincibilityTimerHandle);
		if (bInvincibilityActive)
		{
			CachedCharacter->RemoveRuntimeTag(GetInvincibilityTag());
		}
	}

	HideInvincibilityVFX();
	bInvincibilityActive = false;
	CachedCharacter = nullptr;
}

void UMA_HitInvincibilityEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_HitInvincibilityEffect* Other = Cast<UMA_HitInvincibilityEffect>(Stack);
	if (!Other)
	{
		return;
	}

	InvincibilityDuration += Other->InvincibilityDuration;
	InvincibilityVFXOffset = Other->InvincibilityVFXOffset;
	InvincibilityVFXScale += Other->InvincibilityVFXScale;

	if (Other->InvincibilityVFX)
	{
		InvincibilityVFX = Other->InvincibilityVFX;
		if (ActiveInvincibilityVFXComp)
		{
			HideInvincibilityVFX();
			ShowInvincibilityVFX();
		}
	}
	else if (ActiveInvincibilityVFXComp)
	{
		ApplyScaleToNiagaraComponent(ActiveInvincibilityVFXComp, InvincibilityVFX, InvincibilityVFXScale);
	}

	if (!Other->ActivatedMessage.IsEmpty())
	{
		ActivatedMessage = Other->ActivatedMessage;
		ActivatedMessageColor = Other->ActivatedMessageColor;
	}

	if (!Other->BlockedMessage.IsEmpty())
	{
		BlockedMessage = Other->BlockedMessage;
		BlockedMessageColor = Other->BlockedMessageColor;
	}
}

FGameplayTag UMA_HitInvincibilityEffect::GetInvincibilityTag()
{
	return FGameplayTag::RequestGameplayTag(TEXT("State.Immune.Damage.AfterHit"));
}

void UMA_HitInvincibilityEffect::OnCharacterTakeDamage(AActor* DamagedActor, float Damage,
                                                       const UDamageType* DamageType,
                                                       AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || !CachedCharacter)
	{
		return;
	}

	ActivateInvincibility();
}

void UMA_HitInvincibilityEffect::OnCharacterDamageBlocked(AActor* DamagedActor, float Damage,
                                                          const UDamageType* DamageType,
                                                          const FGameplayTagContainer& BlockingTags,
                                                          AController* InstigatedBy, AActor* DamageCauser)
{
	if (!bInvincibilityActive || !CachedCharacter || Damage <= 0.f || !BlockingTags.HasTagExact(GetInvincibilityTag()))
	{
		return;
	}

	if (!BlockedMessage.IsEmpty())
	{
		CachedCharacter->ShowPlayerMessageImmediate(BlockedMessage, BlockedMessageColor);
	}
}

void UMA_HitInvincibilityEffect::ActivateInvincibility()
{
	if (!CachedCharacter)
	{
		return;
	}

	const FGameplayTag Tag = GetInvincibilityTag();
	if (!bInvincibilityActive)
	{
		CachedCharacter->AddRuntimeTag(Tag);
		bInvincibilityActive = true;
		ShowInvincibilityVFX();

		if (!ActivatedMessage.IsEmpty())
		{
			CachedCharacter->ShowPlayerMessageImmediate(ActivatedMessage, ActivatedMessageColor);
		}
	}

	if (InvincibilityDuration > 0.f)
	{
		CachedCharacter->GetWorldTimerManager().SetTimer(
			InvincibilityTimerHandle,
			this,
			&UMA_HitInvincibilityEffect::ExpireInvincibility,
			InvincibilityDuration,
			false
		);
	}
	else
	{
		CachedCharacter->GetWorldTimerManager().ClearTimer(InvincibilityTimerHandle);
	}
}

void UMA_HitInvincibilityEffect::ExpireInvincibility()
{
	if (!bInvincibilityActive)
	{
		return;
	}

	if (CachedCharacter)
	{
		const FGameplayTag Tag = GetInvincibilityTag();
		CachedCharacter->RemoveRuntimeTag(Tag);
	}

	HideInvincibilityVFX();
	bInvincibilityActive = false;
}

void UMA_HitInvincibilityEffect::ShowInvincibilityVFX()
{
	if (!CachedCharacter || !InvincibilityVFX || ActiveInvincibilityVFXComp)
	{
		return;
	}

	ActiveInvincibilityVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
		InvincibilityVFX,
		CachedCharacter->GetRootComponent(),
		NAME_None,
		InvincibilityVFXOffset,
		FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset,
		false
	);

	if (ActiveInvincibilityVFXComp)
	{
		ApplyScaleToNiagaraComponent(ActiveInvincibilityVFXComp, InvincibilityVFX, InvincibilityVFXScale);
	}
}

void UMA_HitInvincibilityEffect::HideInvincibilityVFX()
{
	if (ActiveInvincibilityVFXComp)
	{
		DeactivateAndDestroyNiagaraComponent(ActiveInvincibilityVFXComp);
	}
}
