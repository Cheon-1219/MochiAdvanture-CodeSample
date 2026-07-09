#include "UI/MA_OptionsWidget.h"
#include "Components/Widget.h"

void UMA_OptionsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ShowGeneralTab();
}

void UMA_OptionsWidget::ShowGeneralTab()
{
	if (GraphicsPanel) GraphicsPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (SoundPanel)    SoundPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (GeneralPanel)  GeneralPanel->SetVisibility(ESlateVisibility::Visible);
	OnGeneralTabShown();
}

void UMA_OptionsWidget::ShowGraphicsTab()
{
	if (GraphicsPanel) GraphicsPanel->SetVisibility(ESlateVisibility::Visible);
	if (SoundPanel)    SoundPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (GeneralPanel)  GeneralPanel->SetVisibility(ESlateVisibility::Collapsed);
	OnGraphicsTabShown();
}

void UMA_OptionsWidget::ShowSoundTab()
{
	if (GraphicsPanel) GraphicsPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (SoundPanel)    SoundPanel->SetVisibility(ESlateVisibility::Visible);
	if (GeneralPanel)  GeneralPanel->SetVisibility(ESlateVisibility::Collapsed);
	OnSoundTabShown();
}

void UMA_OptionsWidget::CloseOptions()
{
	OnOptionsClosed();
	RemoveFromParent();
}
