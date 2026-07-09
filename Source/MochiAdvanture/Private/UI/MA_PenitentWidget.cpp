#include "UI/MA_PenitentWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Contents/MA_PenitentNPC.h"

void UMA_PenitentWidget::OnInitialized()
{
	PenitentNPC = Cast<AMA_PenitentNPC>(OwnerNPC);
	RefreshPreview();
}

void UMA_PenitentWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ConfirmButton->OnClicked.RemoveDynamic(this, &UMA_PenitentWidget::OnConfirmClicked);
	ConfirmButton->OnClicked.AddDynamic(this, &UMA_PenitentWidget::OnConfirmClicked);
}

void UMA_PenitentWidget::OnConfirmClicked()
{
	if (!PenitentNPC) return;

	if (PenitentNPC->TryHPToSoul())
	{
		RefreshPreview();
	}
}

void UMA_PenitentWidget::RefreshPreview()
{
	if (!PenitentNPC) return;

	if (HPCostText)
	{
		HPCostText->SetText(FText::AsNumber(FMath::FloorToInt(PenitentNPC->GetHPCost())));
	}
	if (SoulGainText)
	{
		SoulGainText->SetText(FText::AsNumber(PenitentNPC->GetSoulGain()));
	}
}
