#include "UI/MA_GeneralSettingsWidget.h"

#include "Subsystem/MA_GeneralSettingsSubsystem.h"

void UMA_GeneralSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		OnSettingsLoaded(
			Sub->IsCameraLookAheadEnabled(),
			Sub->IsAutoAimEnabled(),
			Sub->IsOutlinePostProcessEnabled(),
			Sub->IsPixelatePostProcessEnabled(),
			Sub->IsHitStopPostProcessEnabled(),
			Sub->IsLowHealthPostProcessEnabled());
	}
}

void UMA_GeneralSettingsWidget::SetCameraLookAheadEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetCameraLookAheadEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsCameraLookAheadEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsCameraLookAheadEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::SetAutoAimEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetAutoAimEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsAutoAimEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsAutoAimEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::SetOutlinePostProcessEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetOutlinePostProcessEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsOutlinePostProcessEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsOutlinePostProcessEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::SetPixelatePostProcessEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetPixelatePostProcessEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsPixelatePostProcessEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsPixelatePostProcessEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::SetHitStopPostProcessEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetHitStopPostProcessEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsHitStopPostProcessEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsHitStopPostProcessEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::SetLowHealthPostProcessEnabled(bool bEnabled)
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->SetLowHealthPostProcessEnabled(bEnabled);
	}
}

bool UMA_GeneralSettingsWidget::IsLowHealthPostProcessEnabled() const
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		return Sub->IsLowHealthPostProcessEnabled();
	}
	return true;
}

void UMA_GeneralSettingsWidget::Save()
{
	if (UMA_GeneralSettingsSubsystem* Sub = GetGeneralSubsystem())
	{
		Sub->Save();
	}
}

UMA_GeneralSettingsSubsystem* UMA_GeneralSettingsWidget::GetGeneralSubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			return GI->GetSubsystem<UMA_GeneralSettingsSubsystem>();
		}
	}
	return nullptr;
}
