#include "UI/MA_AreaNameWidget.h"

#include "Components/TextBlock.h"

void UMA_AreaNameWidget::SetAreaNameText(const FText& InText)
{
	if (AreaNameTextBlock)
	{
		AreaNameTextBlock->SetText(InText);
	}
}
