#include "UI/MA_ActiveSkillReplaceWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/MA_CharacterBase.h"
#include "UI/MA_AutoImageButtonWidget.h"

namespace
{
	FText ResolveActiveSkillDisplayName(TSubclassOf<UMA_ActiveSkill> SkillClass)
	{
		const UMA_ActiveSkill* SkillCDO = SkillClass ? SkillClass->GetDefaultObject<UMA_ActiveSkill>() : nullptr;
		return SkillCDO ? SkillCDO->GetDisplayName() : FText::GetEmpty();
	}

	TSoftObjectPtr<UTexture2D> ResolveActiveSkillIcon(TSubclassOf<UMA_ActiveSkill> SkillClass)
	{
		const UMA_ActiveSkill* SkillCDO = SkillClass ? SkillClass->GetDefaultObject<UMA_ActiveSkill>() : nullptr;
		return SkillCDO ? SkillCDO->GetIconImage() : TSoftObjectPtr<UTexture2D>();
	}

	void SetSkillIcon(UImage* Image, const TSoftObjectPtr<UTexture2D>& Icon)
	{
		if (!Image)
		{
			return;
		}

		if (UTexture2D* LoadedIcon = Icon.LoadSynchronous())
		{
			Image->SetBrushFromTexture(LoadedIcon, true);
			Image->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			Image->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UMA_ActiveSkillReplaceWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	BindButtons();
	RefreshDisplay();
}

void UMA_ActiveSkillReplaceWidget::InitializeReplacement(
	AMA_CharacterBase* InPlayer,
	TSubclassOf<UMA_ActiveSkill> InNewSkillClass,
	const FMA_RewardItemInfo& InNewSkillInfo)
{
	Player = InPlayer;
	NewSkillClass = InNewSkillClass;
	NewSkillInfo = InNewSkillInfo;
	RefreshDisplay();
}

void UMA_ActiveSkillReplaceWidget::SelectSlot(int32 SlotIndex)
{
	OnReplaceSlotSelected.Broadcast(SlotIndex);
}

void UMA_ActiveSkillReplaceWidget::DeclineReplacement()
{
	OnReplaceDeclined.Broadcast();
}

void UMA_ActiveSkillReplaceWidget::HandleReplaceSlot0Clicked()
{
	SelectSlot(0);
}

void UMA_ActiveSkillReplaceWidget::HandleReplaceSlot1Clicked()
{
	SelectSlot(1);
}

void UMA_ActiveSkillReplaceWidget::HandleDeclineClicked()
{
	DeclineReplacement();
}

void UMA_ActiveSkillReplaceWidget::BindButtons()
{
	if (ReplaceSlotButton0)
	{
		ReplaceSlotButton0->OnAutoButtonClicked.RemoveDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleReplaceSlot0Clicked);
		ReplaceSlotButton0->OnAutoButtonClicked.AddDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleReplaceSlot0Clicked);
	}

	if (ReplaceSlotButton1)
	{
		ReplaceSlotButton1->OnAutoButtonClicked.RemoveDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleReplaceSlot1Clicked);
		ReplaceSlotButton1->OnAutoButtonClicked.AddDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleReplaceSlot1Clicked);
	}

	if (DeclineButton)
	{
		DeclineButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleDeclineClicked);
		DeclineButton->OnAutoButtonClicked.AddDynamic(this, &UMA_ActiveSkillReplaceWidget::HandleDeclineClicked);
	}
}

void UMA_ActiveSkillReplaceWidget::RefreshDisplay()
{
	FMA_RewardItemInfo DisplayInfo = NewSkillInfo;
	if (DisplayInfo.ItemName.IsEmpty())
	{
		DisplayInfo.ItemName = ResolveActiveSkillDisplayName(NewSkillClass);
	}
	if (DisplayInfo.Icon.IsNull())
	{
		DisplayInfo.Icon = ResolveActiveSkillIcon(NewSkillClass);
	}

	if (NewSkillNameText)
	{
		NewSkillNameText->SetText(DisplayInfo.ItemName);
	}

	if (NewSkillDescriptionText)
	{
		NewSkillDescriptionText->SetText(DisplayInfo.Description);
		NewSkillDescriptionText->SetVisibility(DisplayInfo.Description.IsEmpty()
			? ESlateVisibility::Collapsed
			: ESlateVisibility::SelfHitTestInvisible);
	}

	SetSkillIcon(NewSkillIconImage.Get(), DisplayInfo.Icon);

	const UMA_ActiveSkillComponent* ActiveSkillComponent = Player ? Player->GetMAActiveSkillComponent() : nullptr;
	UTextBlock* SlotNameTexts[] = { Slot1NameText.Get(), Slot2NameText.Get() };
	UImage* SlotIconImages[] = { Slot1IconImage.Get(), Slot2IconImage.Get() };
	UMA_AutoImageButtonWidget* SlotButtons[] = { ReplaceSlotButton0.Get(), ReplaceSlotButton1.Get() };

	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		const TSubclassOf<UMA_ActiveSkill> SlotSkillClass = ActiveSkillComponent
			? ActiveSkillComponent->GetSkillClassInSlot(SlotIndex)
			: nullptr;
		const FText SlotName = SlotSkillClass
			? ResolveActiveSkillDisplayName(SlotSkillClass)
			: FText::FromString(FString::Printf(TEXT("Slot %d"), SlotIndex + 1));

		if (SlotNameTexts[SlotIndex])
		{
			SlotNameTexts[SlotIndex]->SetText(SlotName);
		}

		SetSkillIcon(SlotIconImages[SlotIndex], ResolveActiveSkillIcon(SlotSkillClass));

		if (SlotButtons[SlotIndex])
		{
			SlotButtons[SlotIndex]->SetButtonEnabled(SlotSkillClass != nullptr);
		}
	}
}
