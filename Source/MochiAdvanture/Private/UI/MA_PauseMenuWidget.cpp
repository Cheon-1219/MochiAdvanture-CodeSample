#include "UI/MA_PauseMenuWidget.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "UI/MA_OptionsWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"

void UMA_PauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ContinueButton) ContinueButton->OnClicked.AddDynamic(this, &UMA_PauseMenuWidget::Resume);
	if (OptionsButton)  OptionsButton->OnClicked.AddDynamic(this, &UMA_PauseMenuWidget::OpenOptions);
	if (MainMenuButton) MainMenuButton->OnClicked.AddDynamic(this, &UMA_PauseMenuWidget::ReturnToMainMenu);
}

void UMA_PauseMenuWidget::Resume()
{
	CloseOptionsIfOpen();

	APlayerController* PC = GetOwningPlayer();
	if (PC)
	{
		UGameplayStatics::SetGamePaused(this, false);
		if (AMA_PlayerControllerBase* MAPlayerController = Cast<AMA_PlayerControllerBase>(PC))
		{
			MAPlayerController->ApplyDefaultInputMode();
		}
		else
		{
			PC->SetShowMouseCursor(true);
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			PC->SetInputMode(InputMode);
		}
		PC->FlushPressedKeys();
	}
	RemoveFromParent();
}

void UMA_PauseMenuWidget::OpenOptions()
{
	if (!OptionsWidgetClass) return;

	if (IsOptionsOpen())
	{
		return;
	}

	OptionsWidgetInstance = CreateWidget<UMA_OptionsWidget>(GetOwningPlayer(), OptionsWidgetClass);
	if (!OptionsWidgetInstance) return;

	OptionsWidgetInstance->AddToViewport(100);
}

bool UMA_PauseMenuWidget::CloseOptionsIfOpen()
{
	if (!IsOptionsOpen())
	{
		OptionsWidgetInstance = nullptr;
		return false;
	}

	OptionsWidgetInstance->CloseOptions();
	OptionsWidgetInstance = nullptr;
	return true;
}

bool UMA_PauseMenuWidget::IsOptionsOpen() const
{
	return OptionsWidgetInstance && OptionsWidgetInstance->IsInViewport();
}

void UMA_PauseMenuWidget::ReturnToMainMenu()
{
	CloseOptionsIfOpen();
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}
