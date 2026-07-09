#include "Subsystem/MA_GeneralSettingsSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Save/MA_SettingsSaveGame.h"

static const FString GeneralSettingsSaveSlot  = TEXT("MA_Settings");
static const int32   GeneralSettingsUserIndex = 0;

namespace
{
UMA_SettingsSaveGame* LoadOrCreateGeneralSettingsSave()
{
	if (UGameplayStatics::DoesSaveGameExist(GeneralSettingsSaveSlot, GeneralSettingsUserIndex))
	{
		if (UMA_SettingsSaveGame* SaveData = Cast<UMA_SettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(GeneralSettingsSaveSlot, GeneralSettingsUserIndex)))
		{
			return SaveData;
		}
	}

	return Cast<UMA_SettingsSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UMA_SettingsSaveGame::StaticClass()));
}
}

void UMA_GeneralSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettings();
}

void UMA_GeneralSettingsSubsystem::SetCameraLookAheadEnabled(bool bEnabled)
{
	if (bCameraLookAheadEnabled == bEnabled) return;

	bCameraLookAheadEnabled = bEnabled;
	OnCameraLookAheadEnabledChanged.Broadcast(bCameraLookAheadEnabled);
}

void UMA_GeneralSettingsSubsystem::SetAutoAimEnabled(bool bEnabled)
{
	if (bAutoAimEnabled == bEnabled) return;

	bAutoAimEnabled = bEnabled;
	OnAutoAimEnabledChanged.Broadcast(bAutoAimEnabled);
}

void UMA_GeneralSettingsSubsystem::SetOutlinePostProcessEnabled(bool bEnabled)
{
	if (bOutlinePostProcessEnabled == bEnabled) return;

	bOutlinePostProcessEnabled = bEnabled;
	OnOutlinePostProcessEnabledChanged.Broadcast(bOutlinePostProcessEnabled);
}

void UMA_GeneralSettingsSubsystem::SetPixelatePostProcessEnabled(bool bEnabled)
{
	if (bPixelatePostProcessEnabled == bEnabled) return;

	bPixelatePostProcessEnabled = bEnabled;
	OnPixelatePostProcessEnabledChanged.Broadcast(bPixelatePostProcessEnabled);
}

void UMA_GeneralSettingsSubsystem::SetHitStopPostProcessEnabled(bool bEnabled)
{
	if (bHitStopPostProcessEnabled == bEnabled) return;

	bHitStopPostProcessEnabled = bEnabled;
	OnHitStopPostProcessEnabledChanged.Broadcast(bHitStopPostProcessEnabled);
}

void UMA_GeneralSettingsSubsystem::SetLowHealthPostProcessEnabled(bool bEnabled)
{
	if (bLowHealthPostProcessEnabled == bEnabled) return;

	bLowHealthPostProcessEnabled = bEnabled;
	OnLowHealthPostProcessEnabledChanged.Broadcast(bLowHealthPostProcessEnabled);
}

void UMA_GeneralSettingsSubsystem::Save()
{
	UMA_SettingsSaveGame* SaveData = LoadOrCreateGeneralSettingsSave();
	if (!SaveData) return;

	SaveData->bCameraLookAheadEnabled = bCameraLookAheadEnabled;
	SaveData->bAutoAimEnabled = bAutoAimEnabled;
	SaveData->bOutlinePostProcessEnabled = bOutlinePostProcessEnabled;
	SaveData->bPixelatePostProcessEnabled = bPixelatePostProcessEnabled;
	SaveData->bHitStopPostProcessEnabled = bHitStopPostProcessEnabled;
	SaveData->bLowHealthPostProcessEnabled = bLowHealthPostProcessEnabled;
	UGameplayStatics::SaveGameToSlot(SaveData, GeneralSettingsSaveSlot, GeneralSettingsUserIndex);
}

void UMA_GeneralSettingsSubsystem::LoadSettings()
{
	if (UGameplayStatics::DoesSaveGameExist(GeneralSettingsSaveSlot, GeneralSettingsUserIndex))
	{
		if (UMA_SettingsSaveGame* SaveData = Cast<UMA_SettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(GeneralSettingsSaveSlot, GeneralSettingsUserIndex)))
		{
			bCameraLookAheadEnabled = SaveData->bCameraLookAheadEnabled;
			bAutoAimEnabled = SaveData->bAutoAimEnabled;
			bOutlinePostProcessEnabled = SaveData->bOutlinePostProcessEnabled;
			bPixelatePostProcessEnabled = SaveData->bPixelatePostProcessEnabled;
			bHitStopPostProcessEnabled = SaveData->bHitStopPostProcessEnabled;
			bLowHealthPostProcessEnabled = SaveData->bLowHealthPostProcessEnabled;
		}
	}
}
