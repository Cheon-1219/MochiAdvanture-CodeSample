#include "Subsystem/MA_PlayerProgressSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Save/MA_PlayerProgressSaveGame.h"

static const FString PlayerProgressSaveSlot = TEXT("MA_PlayerProgress");
static const int32 PlayerProgressUserIndex = 0;

namespace
{
UMA_PlayerProgressSaveGame* LoadOrCreatePlayerProgressSave()
{
	if (UGameplayStatics::DoesSaveGameExist(PlayerProgressSaveSlot, PlayerProgressUserIndex))
	{
		if (UMA_PlayerProgressSaveGame* SaveData = Cast<UMA_PlayerProgressSaveGame>(
			UGameplayStatics::LoadGameFromSlot(PlayerProgressSaveSlot, PlayerProgressUserIndex)))
		{
			return SaveData;
		}
	}

	return Cast<UMA_PlayerProgressSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UMA_PlayerProgressSaveGame::StaticClass()));
}
}

void UMA_PlayerProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadProgress();
}

void UMA_PlayerProgressSubsystem::AddGems(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	TotalGems += Amount;
	SaveProgress();
	OnGemCountChanged.Broadcast(TotalGems);
}

bool UMA_PlayerProgressSubsystem::SpendGems(int32 Amount)
{
	if (Amount <= 0 || TotalGems < Amount)
	{
		return false;
	}

	TotalGems -= Amount;
	SaveProgress();
	OnGemCountChanged.Broadcast(TotalGems);
	return true;
}

void UMA_PlayerProgressSubsystem::LoadProgress()
{
	if (UGameplayStatics::DoesSaveGameExist(PlayerProgressSaveSlot, PlayerProgressUserIndex))
	{
		if (const UMA_PlayerProgressSaveGame* SaveData = Cast<UMA_PlayerProgressSaveGame>(
			UGameplayStatics::LoadGameFromSlot(PlayerProgressSaveSlot, PlayerProgressUserIndex)))
		{
			TotalGems = FMath::Max(0, SaveData->TotalGems);
			OnGemCountChanged.Broadcast(TotalGems);
		}
	}
}

void UMA_PlayerProgressSubsystem::SaveProgress() const
{
	UMA_PlayerProgressSaveGame* SaveData = LoadOrCreatePlayerProgressSave();
	if (!SaveData)
	{
		return;
	}

	SaveData->TotalGems = FMath::Max(0, TotalGems);
	UGameplayStatics::SaveGameToSlot(SaveData, PlayerProgressSaveSlot, PlayerProgressUserIndex);
}
