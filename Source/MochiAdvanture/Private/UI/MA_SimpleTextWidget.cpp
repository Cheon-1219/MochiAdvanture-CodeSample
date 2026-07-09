#include "UI/MA_SimpleTextWidget.h"

#include "Components/TextBlock.h"

void UMA_SimpleTextWidget::SetText(const FText& InText)
{
	if (LabelText)
	{
		LabelText->SetText(InText);
	}
}
