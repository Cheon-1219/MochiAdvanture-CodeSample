#include "UI/MA_SoundSettingsWidget.h"
#include "Subsystem/MA_SoundSettingsSubsystem.h"

void UMA_SoundSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem())
	{
		OnSettingsLoaded(Sub->GetMasterVolume(), Sub->GetBGMVolume(), Sub->GetSFXVolume());
	}
}

void UMA_SoundSettingsWidget::SetMasterVolume(float Volume)
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) Sub->SetMasterVolume(Volume);
}

void UMA_SoundSettingsWidget::SetBGMVolume(float Volume)
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) Sub->SetBGMVolume(Volume);
}

void UMA_SoundSettingsWidget::SetSFXVolume(float Volume)
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) Sub->SetSFXVolume(Volume);
}

float UMA_SoundSettingsWidget::GetMasterVolume() const
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) return Sub->GetMasterVolume();
	return 1.0f;
}

float UMA_SoundSettingsWidget::GetBGMVolume() const
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) return Sub->GetBGMVolume();
	return 1.0f;
}

float UMA_SoundSettingsWidget::GetSFXVolume() const
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) return Sub->GetSFXVolume();
	return 1.0f;
}

void UMA_SoundSettingsWidget::Save()
{
	if (UMA_SoundSettingsSubsystem* Sub = GetSoundSubsystem()) Sub->Save();
}

UMA_SoundSettingsSubsystem* UMA_SoundSettingsWidget::GetSoundSubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			return GI->GetSubsystem<UMA_SoundSettingsSubsystem>();
		}
	}
	return nullptr;
}
