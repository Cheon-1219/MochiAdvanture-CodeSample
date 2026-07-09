#include "UI/MA_RunRewardDetailsWidget.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Contents/MA_RarityColorData.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"

void UMA_RunRewardDetailsWidget::SetRewardInfo(const FMA_RewardItemInfo& Info)
{
	CachedInfo = Info;

	ItemNameText->SetText(Info.ItemName);
	DescriptionText->SetText(Info.Description);

	if (DetailedDescriptionText)
	{
		const bool bHasDetailedDescription = !Info.DetailedDescription.IsEmpty();
		DetailedDescriptionText->SetText(Info.DetailedDescription);
		DetailedDescriptionText->SetVisibility(bHasDetailedDescription
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (ItemIconImage)
	{
		if (UTexture2D* LoadedIcon = Info.Icon.LoadSynchronous())
		{
			ItemIconImage->SetBrushFromTexture(LoadedIcon, true);
			ItemIconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			ItemIconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	FLinearColor RarityColor = FLinearColor::White;
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		if (UMA_RarityColorData* ColorData = Settings->RarityColorData.LoadSynchronous())
		{
			RarityColor = ColorData->GetColor(Info.Rarity);
		}
	}

	if (RarityLabelText)
	{
		RarityLabelText->SetText(UEnum::GetDisplayValueAsText(Info.Rarity));
		RarityLabelText->SetColorAndOpacity(FSlateColor(RarityColor));
	}

	if (RarityBorder)
	{
		RarityBorder->SetBrushColor(RarityColor);
	}

	if (FlavorText)
	{
		const bool bHasFlavor = !Info.FlavorText.IsEmpty();
		FlavorText->SetText(Info.FlavorText);
		FlavorText->SetVisibility(bHasFlavor
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}
}
