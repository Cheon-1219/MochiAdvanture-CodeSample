#include "UI/MA_RunShopWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Contents/MA_RarityColorData.h"
#include "Contents/MA_RunShopNPC.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

void UMA_RunShopWidget::InitializeShop(AMA_RunShopNPC* InOwnerShop, AMA_CharacterBase* InPlayer)
{
	OwnerShop = InOwnerShop;
	Player = InPlayer;
	RefreshShopDisplay();
}

void UMA_RunShopWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CacheOfferWidgets();
	BindButtons();

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
		if (RunSubsystem)
		{
			RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_RunShopWidget::HandleSoulCountChanged);
			RunSubsystem->OnSoulCountChanged.AddDynamic(this, &UMA_RunShopWidget::HandleSoulCountChanged);
		}
	}

	RefreshShopDisplay();
}

void UMA_RunShopWidget::NativeDestruct()
{
	UnbindButtons();

	if (RunSubsystem)
	{
		RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_RunShopWidget::HandleSoulCountChanged);
	}

	Super::NativeDestruct();
}

void UMA_RunShopWidget::CacheOfferWidgets()
{
	OfferButtons = { OfferButton0, OfferButton1, OfferButton2, OfferButton3, OfferButton4, OfferButton5, OfferButton6 };
	ItemNameTexts = { ItemNameText0, ItemNameText1, ItemNameText2, ItemNameText3, ItemNameText4, ItemNameText5, ItemNameText6 };
	DescriptionTexts = { DescriptionText0, DescriptionText1, DescriptionText2, DescriptionText3, DescriptionText4, DescriptionText5, DescriptionText6 };
	DetailedDescriptionTexts = { DetailedDescriptionText0, DetailedDescriptionText1, DetailedDescriptionText2, DetailedDescriptionText3, DetailedDescriptionText4, DetailedDescriptionText5, DetailedDescriptionText6 };
	RarityLabelTexts = { RarityLabelText0, RarityLabelText1, RarityLabelText2, RarityLabelText3, RarityLabelText4, RarityLabelText5, RarityLabelText6 };
	CostTexts = { CostText0, CostText1, CostText2, CostText3, CostText4, CostText5, CostText6 };
	SoldOutTexts = { SoldOutText0, SoldOutText1, SoldOutText2, SoldOutText3, SoldOutText4, SoldOutText5, SoldOutText6 };
	ItemIconImages = { ItemIconImage0, ItemIconImage1, ItemIconImage2, ItemIconImage3, ItemIconImage4, ItemIconImage5, ItemIconImage6 };
	RarityBorders = { RarityBorder0, RarityBorder1, RarityBorder2, RarityBorder3, RarityBorder4, RarityBorder5, RarityBorder6 };
}

void UMA_RunShopWidget::BindButtons()
{
	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnCloseClicked);
		CloseButton->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnCloseClicked);
	}

	if (OfferButton0)
	{
		OfferButton0->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer0Clicked);
		OfferButton0->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer0Clicked);
	}
	if (OfferButton1)
	{
		OfferButton1->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer1Clicked);
		OfferButton1->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer1Clicked);
	}
	if (OfferButton2)
	{
		OfferButton2->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer2Clicked);
		OfferButton2->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer2Clicked);
	}
	if (OfferButton3)
	{
		OfferButton3->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer3Clicked);
		OfferButton3->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer3Clicked);
	}
	if (OfferButton4)
	{
		OfferButton4->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer4Clicked);
		OfferButton4->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer4Clicked);
	}
	if (OfferButton5)
	{
		OfferButton5->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer5Clicked);
		OfferButton5->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer5Clicked);
	}
	if (OfferButton6)
	{
		OfferButton6->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer6Clicked);
		OfferButton6->OnClicked.AddDynamic(this, &UMA_RunShopWidget::OnOffer6Clicked);
	}
}

void UMA_RunShopWidget::UnbindButtons()
{
	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnCloseClicked);
	}
	if (OfferButton0)
	{
		OfferButton0->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer0Clicked);
	}
	if (OfferButton1)
	{
		OfferButton1->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer1Clicked);
	}
	if (OfferButton2)
	{
		OfferButton2->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer2Clicked);
	}
	if (OfferButton3)
	{
		OfferButton3->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer3Clicked);
	}
	if (OfferButton4)
	{
		OfferButton4->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer4Clicked);
	}
	if (OfferButton5)
	{
		OfferButton5->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer5Clicked);
	}
	if (OfferButton6)
	{
		OfferButton6->OnClicked.RemoveDynamic(this, &UMA_RunShopWidget::OnOffer6Clicked);
	}
}

void UMA_RunShopWidget::RefreshShopDisplay()
{
	if (SoulCountText && RunSubsystem)
	{
		SoulCountText->SetText(FText::AsNumber(RunSubsystem->GetTotalSouls()));
	}

	if (!OwnerShop)
	{
		for (int32 Index = 0; Index < OfferButtons.Num(); ++Index)
		{
			if (OfferButtons[Index])
			{
				OfferButtons[Index]->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		return;
	}

	if (ShopNameText)
	{
		ShopNameText->SetText(OwnerShop->GetShopDisplayName());
	}

	if (ShopDescriptionText)
	{
		ShopDescriptionText->SetText(OwnerShop->GetShopDescription());
	}

	for (int32 Index = 0; Index < OfferButtons.Num(); ++Index)
	{
		RefreshOfferDisplay(Index);
	}

	OnShopDisplayRefreshed();
}

void UMA_RunShopWidget::RefreshOfferDisplay(int32 OfferIndex)
{
	if (!OfferButtons.IsValidIndex(OfferIndex) || !OfferButtons[OfferIndex])
	{
		return;
	}

	FMA_RunShopOffer Offer;
	const bool bHasOffer = OwnerShop && OwnerShop->GetOffer(OfferIndex, Offer);
	OfferButtons[OfferIndex]->SetVisibility(bHasOffer ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bHasOffer)
	{
		return;
	}

	const bool bCanPurchase = OwnerShop->CanPurchaseOffer(OfferIndex, Player);
	OfferButtons[OfferIndex]->SetIsEnabled(bCanPurchase);

	if (ItemNameTexts.IsValidIndex(OfferIndex) && ItemNameTexts[OfferIndex])
	{
		ItemNameTexts[OfferIndex]->SetText(Offer.RewardInfo.ItemName);
	}

	if (DescriptionTexts.IsValidIndex(OfferIndex) && DescriptionTexts[OfferIndex])
	{
		DescriptionTexts[OfferIndex]->SetText(Offer.RewardInfo.Description);
	}

	if (DetailedDescriptionTexts.IsValidIndex(OfferIndex) && DetailedDescriptionTexts[OfferIndex])
	{
		const bool bHasDetailedDescription = !Offer.RewardInfo.DetailedDescription.IsEmpty();
		DetailedDescriptionTexts[OfferIndex]->SetText(Offer.RewardInfo.DetailedDescription);
		DetailedDescriptionTexts[OfferIndex]->SetVisibility(bHasDetailedDescription
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	FLinearColor RarityColor = FLinearColor::White;
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		if (UMA_RarityColorData* ColorData = Settings->RarityColorData.LoadSynchronous())
		{
			RarityColor = ColorData->GetColor(Offer.RewardInfo.Rarity);
		}
	}

	if (RarityLabelTexts.IsValidIndex(OfferIndex) && RarityLabelTexts[OfferIndex])
	{
		RarityLabelTexts[OfferIndex]->SetText(UEnum::GetDisplayValueAsText(Offer.RewardInfo.Rarity));
		RarityLabelTexts[OfferIndex]->SetColorAndOpacity(FSlateColor(RarityColor));
	}

	if (RarityBorders.IsValidIndex(OfferIndex) && RarityBorders[OfferIndex])
	{
		RarityBorders[OfferIndex]->SetBrushColor(RarityColor);
	}

	if (CostTexts.IsValidIndex(OfferIndex) && CostTexts[OfferIndex])
	{
		CostTexts[OfferIndex]->SetText(FText::Format(
			FText::FromString(TEXT("{0} Soul")),
			FText::AsNumber(Offer.Cost)));
	}

	if (SoldOutTexts.IsValidIndex(OfferIndex) && SoldOutTexts[OfferIndex])
	{
		SoldOutTexts[OfferIndex]->SetVisibility(Offer.bSoldOut
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (ItemIconImages.IsValidIndex(OfferIndex) && ItemIconImages[OfferIndex])
	{
		if (UTexture2D* LoadedIcon = Offer.RewardInfo.Icon.LoadSynchronous())
		{
			ItemIconImages[OfferIndex]->SetBrushFromTexture(LoadedIcon, true);
			ItemIconImages[OfferIndex]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			ItemIconImages[OfferIndex]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UMA_RunShopWidget::HandleOfferClicked(int32 OfferIndex)
{
	if (OwnerShop && OwnerShop->PurchaseOffer(OfferIndex, Player))
	{
		RefreshShopDisplay();
	}
	else
	{
		RefreshShopDisplay();
	}
}

void UMA_RunShopWidget::OnCloseClicked()
{
	if (OwnerShop)
	{
		OwnerShop->CloseShop();
	}
}

void UMA_RunShopWidget::HandleSoulCountChanged(int32 NewSoulCount)
{
	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(NewSoulCount));
	}
	RefreshShopDisplay();
}

void UMA_RunShopWidget::OnOffer0Clicked()
{
	HandleOfferClicked(0);
}

void UMA_RunShopWidget::OnOffer1Clicked()
{
	HandleOfferClicked(1);
}

void UMA_RunShopWidget::OnOffer2Clicked()
{
	HandleOfferClicked(2);
}

void UMA_RunShopWidget::OnOffer3Clicked()
{
	HandleOfferClicked(3);
}

void UMA_RunShopWidget::OnOffer4Clicked()
{
	HandleOfferClicked(4);
}

void UMA_RunShopWidget::OnOffer5Clicked()
{
	HandleOfferClicked(5);
}

void UMA_RunShopWidget::OnOffer6Clicked()
{
	HandleOfferClicked(6);
}
