#include "UI/MA_BaseNPCWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Contents/MA_BaseNPC.h"
#include "Subsystem/MA_RunSubsystem.h"

void UMA_BaseNPCWidget::InitializeWidget(AMA_BaseNPC* InNPC)
{
	OwnerNPC = InNPC;
}

void UMA_BaseNPCWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnCloseClicked);
		CloseButton->OnClicked.AddDynamic(this, &UMA_BaseNPCWidget::OnCloseClicked);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
		if (RunSubsystem)
		{
			RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_BaseNPCWidget::HandleSoulCountChanged);
			RunSubsystem->OnSoulCountChanged.AddDynamic(this, &UMA_BaseNPCWidget::HandleSoulCountChanged);
		}
	}

	if (SoulCountText && RunSubsystem)
	{
		SoulCountText->SetText(FText::AsNumber(RunSubsystem->GetTotalSouls()));
	}
	CacheChoiceWidgets();
	BindChoiceButtons();
	RefreshNPCDisplay();
	OnInitialized();
}

void UMA_BaseNPCWidget::NativeDestruct()
{
	UnbindChoiceButtons();

	if (RunSubsystem)
	{
		RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_BaseNPCWidget::HandleSoulCountChanged);
	}
	Super::NativeDestruct();
}

void UMA_BaseNPCWidget::OnCloseClicked()
{
	if (OwnerNPC)
	{
		OwnerNPC->CloseNPC();
	}
}

void UMA_BaseNPCWidget::HandleSoulCountChanged(int32 NewSoulCount)
{
	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(NewSoulCount));
	}
	RefreshNPCDisplay();
	OnSoulCountChanged(NewSoulCount);
}

void UMA_BaseNPCWidget::CacheChoiceWidgets()
{
	ChoiceButtons.Reset();
	ChoiceButtons.Add(ChoiceButton0);
	ChoiceButtons.Add(ChoiceButton1);
	ChoiceButtons.Add(ChoiceButton2);
	ChoiceButtons.Add(ChoiceButton3);

	ChoiceTexts.Reset();
	ChoiceTexts.Add(ChoiceText0);
	ChoiceTexts.Add(ChoiceText1);
	ChoiceTexts.Add(ChoiceText2);
	ChoiceTexts.Add(ChoiceText3);

	ChoiceDescriptionTexts.Reset();
	ChoiceDescriptionTexts.Add(ChoiceDescriptionText0);
	ChoiceDescriptionTexts.Add(ChoiceDescriptionText1);
	ChoiceDescriptionTexts.Add(ChoiceDescriptionText2);
	ChoiceDescriptionTexts.Add(ChoiceDescriptionText3);
}

void UMA_BaseNPCWidget::BindChoiceButtons()
{
	if (ChoiceButton0)
	{
		ChoiceButton0->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice0Clicked);
		ChoiceButton0->OnClicked.AddDynamic(this, &UMA_BaseNPCWidget::OnChoice0Clicked);
	}
	if (ChoiceButton1)
	{
		ChoiceButton1->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice1Clicked);
		ChoiceButton1->OnClicked.AddDynamic(this, &UMA_BaseNPCWidget::OnChoice1Clicked);
	}
	if (ChoiceButton2)
	{
		ChoiceButton2->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice2Clicked);
		ChoiceButton2->OnClicked.AddDynamic(this, &UMA_BaseNPCWidget::OnChoice2Clicked);
	}
	if (ChoiceButton3)
	{
		ChoiceButton3->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice3Clicked);
		ChoiceButton3->OnClicked.AddDynamic(this, &UMA_BaseNPCWidget::OnChoice3Clicked);
	}
}

void UMA_BaseNPCWidget::UnbindChoiceButtons()
{
	if (ChoiceButton0)
	{
		ChoiceButton0->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice0Clicked);
	}
	if (ChoiceButton1)
	{
		ChoiceButton1->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice1Clicked);
	}
	if (ChoiceButton2)
	{
		ChoiceButton2->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice2Clicked);
	}
	if (ChoiceButton3)
	{
		ChoiceButton3->OnClicked.RemoveDynamic(this, &UMA_BaseNPCWidget::OnChoice3Clicked);
	}
}

void UMA_BaseNPCWidget::RefreshNPCDisplay()
{
	if (!OwnerNPC)
	{
		ActiveChoices.Reset();
		return;
	}

	if (NPCNameText)
	{
		NPCNameText->SetText(OwnerNPC->GetNPCDisplayName());
	}

	if (NPCDescriptionText)
	{
		NPCDescriptionText->SetText(OwnerNPC->GetNPCBodyText());
	}

	if (NPCPortraitImage)
	{
		if (UTexture2D* Portrait = OwnerNPC->GetNPCPortrait())
		{
			NPCPortraitImage->SetBrushFromTexture(Portrait, true);
			NPCPortraitImage->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			NPCPortraitImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	ActiveChoices = OwnerNPC->GetNPCChoices();

	for (int32 Index = 0; Index < ChoiceButtons.Num(); ++Index)
	{
		UButton* ChoiceButton = ChoiceButtons[Index];
		if (!ChoiceButton)
		{
			continue;
		}

		const bool bHasChoice = ActiveChoices.IsValidIndex(Index);
		ChoiceButton->SetVisibility(bHasChoice ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		ChoiceButton->SetIsEnabled(bHasChoice && ActiveChoices[Index].bEnabled);

		if (ChoiceTexts.IsValidIndex(Index) && ChoiceTexts[Index])
		{
			ChoiceTexts[Index]->SetVisibility(bHasChoice ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			if (bHasChoice)
			{
				ChoiceTexts[Index]->SetText(ActiveChoices[Index].ChoiceText);
			}
		}

		if (ChoiceDescriptionTexts.IsValidIndex(Index) && ChoiceDescriptionTexts[Index])
		{
			const bool bHasDescription = bHasChoice && !ActiveChoices[Index].ChoiceDescription.IsEmpty();
			ChoiceDescriptionTexts[Index]->SetVisibility(bHasDescription ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			if (bHasDescription)
			{
				ChoiceDescriptionTexts[Index]->SetText(ActiveChoices[Index].ChoiceDescription);
			}
		}
	}
}

void UMA_BaseNPCWidget::HandleChoiceClicked(int32 ChoiceIndex)
{
	if (!OwnerNPC)
	{
		return;
	}

	ActiveChoices = OwnerNPC->GetNPCChoices();
	if (!ActiveChoices.IsValidIndex(ChoiceIndex))
	{
		RefreshNPCDisplay();
		return;
	}

	const FMA_NPCChoice Choice = ActiveChoices[ChoiceIndex];
	if (!Choice.bEnabled)
	{
		RefreshNPCDisplay();
		return;
	}

	OwnerNPC->HandleNPCChoiceSelected(Choice.ChoiceId, ChoiceIndex);
	if (!Choice.NextNodeId.IsNone())
	{
		OwnerNPC->SetCurrentDialogueNode(Choice.NextNodeId);
	}

	if (Choice.bCloseAfterSelected)
	{
		OwnerNPC->CloseNPC();
	}
	else
	{
		RefreshNPCDisplay();
	}
}

void UMA_BaseNPCWidget::OnChoice0Clicked()
{
	HandleChoiceClicked(0);
}

void UMA_BaseNPCWidget::OnChoice1Clicked()
{
	HandleChoiceClicked(1);
}

void UMA_BaseNPCWidget::OnChoice2Clicked()
{
	HandleChoiceClicked(2);
}

void UMA_BaseNPCWidget::OnChoice3Clicked()
{
	HandleChoiceClicked(3);
}
