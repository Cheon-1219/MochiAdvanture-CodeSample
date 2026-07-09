#include "Player/Passive/Effects/MA_HitSoulLossEffect.h"

#include "Engine/GameInstance.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

void UMA_HitSoulLossEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;

	CachedCharacter = Character;
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_HitSoulLossEffect::OnCharacterTakeDamage);
}

void UMA_HitSoulLossEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (Character)
	{
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_HitSoulLossEffect::OnCharacterTakeDamage);
	}

	CachedCharacter = nullptr;
}

void UMA_HitSoulLossEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_HitSoulLossEffect* Other = Cast<UMA_HitSoulLossEffect>(Stack);
	if (!Other) return;

	SoulLossAmount += Other->SoulLossAmount;
	if (!Other->HitMessage.IsEmpty())
	{
		HitMessage = Other->HitMessage;
		HitMessageColor = Other->HitMessageColor;
	}
}

void UMA_HitSoulLossEffect::OnCharacterTakeDamage(AActor* DamagedActor, float Damage,
                                                  const UDamageType* DamageType,
                                                  AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || SoulLossAmount <= 0 || !CachedCharacter)
	{
		return;
	}

	UGameInstance* GameInstance = CachedCharacter->GetGameInstance();
	if (!GameInstance)
	{
		return;
	}

	UMA_RunSubsystem* RunSubsystem = GameInstance->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSubsystem)
	{
		return;
	}

	if (RunSubsystem->SpendSouls(SoulLossAmount))
	{
		if (!HitMessage.IsEmpty())
		{
			CachedCharacter->ShowPlayerMessageImmediate(HitMessage, HitMessageColor);
		}
		return;
	}

	const int32 CurrentSouls = RunSubsystem->GetTotalSouls();
	if (CurrentSouls > 0)
	{
		RunSubsystem->SpendSouls(CurrentSouls);
		if (!HitMessage.IsEmpty())
		{
			CachedCharacter->ShowPlayerMessageImmediate(HitMessage, HitMessageColor);
		}
	}
}
