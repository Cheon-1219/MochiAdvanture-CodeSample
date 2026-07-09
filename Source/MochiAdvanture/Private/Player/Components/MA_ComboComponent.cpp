#include "Player/Components/MA_ComboComponent.h"

#include "Engine/World.h"
#include "GameMode/MA_RunGameMode.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

UMA_ComboComponent::UMA_ComboComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMA_ComboComponent::BeginPlay()
{
	Super::BeginPlay();

	Character = GetOwnerCharacter();
	PlayerState = GetMAPlayerState();

	if (!Character)
	{
		UE_LOG(LogTemp, Error, TEXT("[ComboComponent] Character is NULL"));
		return;
	}

	Character->OnEnemyKilled.RemoveDynamic(this, &UMA_ComboComponent::HandleEnemyKilled);
	Character->OnEnemyKilled.AddDynamic(this, &UMA_ComboComponent::HandleEnemyKilled);
	Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_ComboComponent::HandleActualDamageTaken);
	Character->OnActualDamageTaken.AddDynamic(this, &UMA_ComboComponent::HandleActualDamageTaken);

	ApplyComboStatScale();
	BroadcastComboChanged();
}

void UMA_ComboComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Character)
	{
		Character->OnEnemyKilled.RemoveDynamic(this, &UMA_ComboComponent::HandleEnemyKilled);
		Character->OnActualDamageTaken.RemoveDynamic(this, &UMA_ComboComponent::HandleActualDamageTaken);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ComboResetTimerHandle);
	}

	ComboCount = 0;
	CurrentStatScale = 0.f;
	CurrentResetDelay = 0.f;
	ApplyComboStatScale();

	Super::EndPlay(EndPlayReason);
}

float UMA_ComboComponent::GetRemainingResetTime() const
{
	UWorld* World = GetWorld();
	if (!World || !ComboResetTimerHandle.IsValid())
	{
		return 0.f;
	}

	return FMath::Max(0.f, World->GetTimerManager().GetTimerRemaining(ComboResetTimerHandle));
}

void UMA_ComboComponent::HandleEnemyKilled()
{
	IncrementCombo();
}

void UMA_ComboComponent::HandleActualDamageTaken(
	AActor* DamagedActor,
	float Damage,
	const UDamageType* DamageType,
	AController* InstigatedBy,
	AActor* DamageCauser)
{
	(void)DamagedActor;
	(void)DamageType;
	(void)InstigatedBy;
	(void)DamageCauser;

	if (Damage > 0.f)
	{
		ResetCombo();
	}
}

void UMA_ComboComponent::IncrementCombo()
{
	const int32 ClampedMaxCombo = FMath::Max(1, MaxComboCount);
	const int32 NewComboCount = FMath::Min(ComboCount + 1, ClampedMaxCombo);

	if (ComboCount != NewComboCount)
	{
		ComboCount = NewComboCount;
		ApplyComboStatScale();
		BroadcastComboChanged();
	}
	else
	{
		BroadcastComboChanged();
	}

	RestartResetTimer();
}

void UMA_ComboComponent::ResetCombo()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ComboResetTimerHandle);
	}
	CurrentResetDelay = 0.f;

	if (ComboCount == 0 && FMath::IsNearlyZero(CurrentStatScale))
	{
		return;
	}

	ComboCount = 0;
	ApplyComboStatScale();
	BroadcastComboChanged();
}

void UMA_ComboComponent::RestartResetTimer()
{
	UWorld* World = GetWorld();
	if (!World || ComboCount <= 0)
	{
		return;
	}

	const float ResetDelay = ResolveComboResetDelay();
	if (ResetDelay <= KINDA_SMALL_NUMBER)
	{
		CurrentResetDelay = 0.f;
		ResetCombo();
		return;
	}

	CurrentResetDelay = ResetDelay;
	World->GetTimerManager().SetTimer(ComboResetTimerHandle, this, &UMA_ComboComponent::ResetCombo, ResetDelay, false);
}

void UMA_ComboComponent::ApplyComboStatScale()
{
	const int32 EffectiveComboForStats = FMath::Clamp(ComboCount, 0, FMath::Max(0, MaxStatComboCount));
	CurrentStatScale = FMath::Max(0.f, StatScalePerCombo) * static_cast<float>(EffectiveComboForStats);

	if (!PlayerState)
	{
		PlayerState = GetMAPlayerState();
	}

	if (PlayerState)
	{
		PlayerState->SetComboFinalStatScale(CurrentStatScale);
	}
}

void UMA_ComboComponent::BroadcastComboChanged()
{
	OnComboChanged.Broadcast(ComboCount, CurrentStatScale);
}

float UMA_ComboComponent::ResolveComboResetDelay() const
{
	if (UWorld* World = GetWorld())
	{
		if (const AMA_RunGameMode* RunGameMode = World->GetAuthGameMode<AMA_RunGameMode>())
		{
			return FMath::Max(0.f, RunGameMode->GetComboResetDelay());
		}
	}

	return 3.f;
}

AMA_CharacterBase* UMA_ComboComponent::GetOwnerCharacter() const
{
	return Cast<AMA_CharacterBase>(GetOwner());
}

AMA_PlayerStateBase* UMA_ComboComponent::GetMAPlayerState() const
{
	const AMA_CharacterBase* OwnerCharacter = Character ? Character.Get() : GetOwnerCharacter();
	return OwnerCharacter ? OwnerCharacter->GetMAPlayerState() : nullptr;
}
