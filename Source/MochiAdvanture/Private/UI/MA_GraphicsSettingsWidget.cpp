#include "UI/MA_GraphicsSettingsWidget.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"

void UMA_GraphicsSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	if (!Settings) return;

	const FIntPoint Res = Settings->GetScreenResolution();
	const int32 QualityPreset = Settings->GetOverallScalabilityLevel();
	OnSettingsLoaded(
		QualityPreset,
		Settings->IsVSyncEnabled(),
		static_cast<int32>(Settings->GetFullscreenMode()),
		Res.X, Res.Y
	);
	OnQualityPresetChanged(QualityPreset);
}

void UMA_GraphicsSettingsWidget::SetQualityPreset(int32 Level)
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(Level);
		OnQualityPresetChanged(Settings->GetOverallScalabilityLevel());
	}
}

int32 UMA_GraphicsSettingsWidget::GetQualityPreset() const
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return Settings->GetOverallScalabilityLevel();
	}
	return 2;
}

void UMA_GraphicsSettingsWidget::SetVSyncEnabled(bool bEnabled)
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetVSyncEnabled(bEnabled);
	}
}

bool UMA_GraphicsSettingsWidget::IsVSyncEnabled() const
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return Settings->IsVSyncEnabled();
	}
	return false;
}

void UMA_GraphicsSettingsWidget::SetWindowMode(int32 ModeIndex)
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		EWindowMode::Type Mode = EWindowMode::Windowed;
		if (ModeIndex == 0)      Mode = EWindowMode::Fullscreen;
		else if (ModeIndex == 1) Mode = EWindowMode::WindowedFullscreen;
		Settings->SetFullscreenMode(Mode);
	}
}

int32 UMA_GraphicsSettingsWidget::GetWindowMode() const
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return static_cast<int32>(Settings->GetFullscreenMode());
	}
	return 2;
}

void UMA_GraphicsSettingsWidget::SetResolution(int32 Width, int32 Height)
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetScreenResolution(FIntPoint(Width, Height));
	}
}

int32 UMA_GraphicsSettingsWidget::GetResolutionWidth() const
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return Settings->GetScreenResolution().X;
	}
	return 1920;
}

int32 UMA_GraphicsSettingsWidget::GetResolutionHeight() const
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return Settings->GetScreenResolution().Y;
	}
	return 1080;
}

void UMA_GraphicsSettingsWidget::SetResolutionFromString(const FString& ResolutionString)
{
	TArray<FString> Parts;
	ResolutionString.ParseIntoArray(Parts, TEXT("x"));
	if (Parts.Num() == 2)
	{
		SetResolution(FCString::Atoi(*Parts[0]), FCString::Atoi(*Parts[1]));
	}
}

TArray<FString> UMA_GraphicsSettingsWidget::GetSupportedResolutionOptions() const
{
	TArray<FIntPoint> Resolutions;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);

	if (Resolutions.IsEmpty())
	{
		Resolutions = { {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160} };
	}

	TArray<FString> Options;
	for (const FIntPoint& Res : Resolutions)
	{
		Options.Add(FString::Printf(TEXT("%dx%d"), Res.X, Res.Y));
	}
	return Options;
}

void UMA_GraphicsSettingsWidget::ApplyAndSave()
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
}
