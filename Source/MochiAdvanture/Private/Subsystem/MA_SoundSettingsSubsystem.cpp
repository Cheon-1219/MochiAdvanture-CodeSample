#include "Subsystem/MA_SoundSettingsSubsystem.h"

#include "GameMode/MA_RunSystemSettings.h"
#include "Save/MA_SettingsSaveGame.h"
#include "Subsystem/MA_BGMSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

static const FString SoundSettingsSaveSlot  = TEXT("MA_Settings");
static const int32   SoundSettingsUserIndex = 0;

namespace
{
UMA_SettingsSaveGame* LoadOrCreateSoundSettingsSave()
{
	if (UGameplayStatics::DoesSaveGameExist(SoundSettingsSaveSlot, SoundSettingsUserIndex))
	{
		if (UMA_SettingsSaveGame* SaveData = Cast<UMA_SettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(SoundSettingsSaveSlot, SoundSettingsUserIndex)))
		{
			return SaveData;
		}
	}

	return Cast<UMA_SettingsSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UMA_SettingsSaveGame::StaticClass()));
}
}

void UMA_SoundSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	CachedSoundMix    = Settings->SoundMix.LoadSynchronous();
	CachedMasterClass = Settings->MasterSoundClass.LoadSynchronous();
	CachedBGMClass    = Settings->BGMSoundClass.LoadSynchronous();
	CachedSFXClass    = Settings->SFXSoundClass.LoadSynchronous();

	LoadVolumes();
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		ApplyAll(World);
	}
	RestoreBGMPlaybackIfAudible();

	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMA_SoundSettingsSubsystem::OnMapLoaded);
}

void UMA_SoundSettingsSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	Super::Deinitialize();
}

void UMA_SoundSettingsSubsystem::SetMasterVolume(float Volume)
{
	MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		ApplyVolume(World, CachedMasterClass, MasterVolume);
	}
	RestoreBGMPlaybackIfAudible();
}

void UMA_SoundSettingsSubsystem::SetBGMVolume(float Volume)
{
	BGMVolume = FMath::Clamp(Volume, 0.f, 1.f);
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		ApplyVolume(World, CachedBGMClass, BGMVolume);
	}
	RestoreBGMPlaybackIfAudible();
}

void UMA_SoundSettingsSubsystem::SetSFXVolume(float Volume)
{
	SFXVolume = FMath::Clamp(Volume, 0.f, 1.f);
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		ApplyVolume(World, CachedSFXClass, SFXVolume);
	}
}

void UMA_SoundSettingsSubsystem::Save()
{
	UMA_SettingsSaveGame* SaveData = LoadOrCreateSoundSettingsSave();
	if (!SaveData) return;

	SaveData->MasterVolume = MasterVolume;
	SaveData->BGMVolume    = BGMVolume;
	SaveData->SFXVolume    = SFXVolume;
	UGameplayStatics::SaveGameToSlot(SaveData, SoundSettingsSaveSlot, SoundSettingsUserIndex);
}

void UMA_SoundSettingsSubsystem::LoadVolumes()
{
	if (UGameplayStatics::DoesSaveGameExist(SoundSettingsSaveSlot, SoundSettingsUserIndex))
	{
		if (UMA_SettingsSaveGame* SaveData = Cast<UMA_SettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(SoundSettingsSaveSlot, SoundSettingsUserIndex)))
		{
			MasterVolume = SaveData->MasterVolume;
			BGMVolume    = SaveData->BGMVolume;
			SFXVolume    = SaveData->SFXVolume;
		}
	}
}

void UMA_SoundSettingsSubsystem::ApplyAll(UWorld* World)
{
	ApplyVolume(World, CachedMasterClass, MasterVolume);
	ApplyVolume(World, CachedBGMClass,    BGMVolume);
	ApplyVolume(World, CachedSFXClass,    SFXVolume);
}

void UMA_SoundSettingsSubsystem::ApplyVolume(UWorld* World, USoundClass* SoundClass, float Volume)
{
	if (!CachedSoundMix || !SoundClass || !World) return;
	UGameplayStatics::SetSoundMixClassOverride(World, CachedSoundMix, SoundClass, Volume, 1.0f, 0.0f, true);
	UGameplayStatics::PushSoundMixModifier(World, CachedSoundMix);
}

void UMA_SoundSettingsSubsystem::RestoreBGMPlaybackIfAudible()
{
	if (MasterVolume <= KINDA_SMALL_NUMBER || BGMVolume <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMA_BGMSubsystem* BGMSubsystem = GI->GetSubsystem<UMA_BGMSubsystem>())
		{
			BGMSubsystem->RestoreCurrentBGMIfNeeded();
		}
	}
}

void UMA_SoundSettingsSubsystem::OnMapLoaded(UWorld* LoadedWorld)
{
	ApplyAll(LoadedWorld);
	RestoreBGMPlaybackIfAudible();
}
