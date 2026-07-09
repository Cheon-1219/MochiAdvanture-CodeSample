#include "Player/Passive/Effects/MA_RoomEntryHealEffect.h"

#include "GameMode/MA_RunGameMode.h"
#include "Player/MA_CharacterBase.h"
#include "TimerManager.h"

void UMA_RoomEntryHealEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character)
	{
		return;
	}

	CachedCharacter = Character;
	if (UWorld* World = Character->GetWorld())
	{
		CachedRunGameMode = Cast<AMA_RunGameMode>(World->GetAuthGameMode());
	}

	if (CachedRunGameMode)
	{
		CachedRunGameMode->OnRoomTransitionFinished.RemoveDynamic(this, &UMA_RoomEntryHealEffect::HandleRoomTransitionFinished);
		CachedRunGameMode->OnRoomTransitionFinished.AddDynamic(this, &UMA_RoomEntryHealEffect::HandleRoomTransitionFinished);
	}
}

void UMA_RoomEntryHealEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);

	if (CachedRunGameMode)
	{
		CachedRunGameMode->OnRoomTransitionFinished.RemoveDynamic(this, &UMA_RoomEntryHealEffect::HandleRoomTransitionFinished);
	}

	if (CachedCharacter)
	{
		if (UWorld* World = CachedCharacter->GetWorld())
		{
			World->GetTimerManager().ClearTimer(RoomEntryHealTimerHandle);
		}
	}

	CachedRunGameMode = nullptr;
	CachedCharacter = nullptr;
}

void UMA_RoomEntryHealEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);

	const UMA_RoomEntryHealEffect* Other = Cast<UMA_RoomEntryHealEffect>(Stack);
	if (!Other)
	{
		return;
	}

	BaseHealAmount += Other->BaseHealAmount;
	MaxHealthReceiveMultiplier += Other->MaxHealthReceiveMultiplier;
	if (!Other->HealMessage.IsEmpty())
	{
		HealMessage = Other->HealMessage;
		MessageColor = Other->MessageColor;
	}
}

void UMA_RoomEntryHealEffect::HandleRoomTransitionFinished(FName LoadedLevelName)
{
	(void)LoadedLevelName;
	if (!CachedCharacter)
	{
		return;
	}

	if (UWorld* World = CachedCharacter->GetWorld())
	{
		World->GetTimerManager().ClearTimer(RoomEntryHealTimerHandle);
		World->GetTimerManager().SetTimer(
			RoomEntryHealTimerHandle,
			this,
			&UMA_RoomEntryHealEffect::ApplyRoomEntryHeal,
			1.f,
			false
		);
	}
}

void UMA_RoomEntryHealEffect::ApplyRoomEntryHeal()
{
	if (!CachedCharacter)
	{
		return;
	}

	const FMAPlayerRuntimeStatSet RuntimeStats = CachedCharacter->GetRuntimeStats();
	const float RequestedHealAmount = BaseHealAmount + RuntimeStats.MaxHealth * MaxHealthReceiveMultiplier;
	const float MissingHealth = RuntimeStats.MaxHealth - RuntimeStats.CurrentHealth;
	const float ActualHealAmount = FMath::Min(RequestedHealAmount, MissingHealth);

	if (ActualHealAmount <= 0.f)
	{
		return;
	}

	CachedCharacter->Heal(ActualHealAmount);

	if (!HealMessage.IsEmpty())
	{
		CachedCharacter->ShowPlayerMessage(HealMessage, MessageColor);
	}
}
