// DEPRECATED: 더 이상 사용되지 않는 클래스입니다. 더미 데이터 보존용.
#include "UI/MA_ShopWidget_Dep.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Contents/MA_ShopNPC_Dep.h"
#include "Subsystem/MA_RunSubsystem.h"

void UMA_ShopWidget_Dep::OnInitialized()
{
	ShopNPC = Cast<AMA_ShopNPC_Dep>(OwnerNPC);
	if (ShopNPC)
	{
		ShopNPC->InitForNewVisit();
	}
	RefreshDisplay();
}

void UMA_ShopWidget_Dep::NativeConstruct()
{
	Super::NativeConstruct();

	BuyButton->OnClicked.RemoveDynamic(this, &UMA_ShopWidget_Dep::OnBuyClicked);
	RerollButton->OnClicked.RemoveDynamic(this, &UMA_ShopWidget_Dep::OnRerollClicked);

	BuyButton->OnClicked.AddDynamic(this, &UMA_ShopWidget_Dep::OnBuyClicked);
	RerollButton->OnClicked.AddDynamic(this, &UMA_ShopWidget_Dep::OnRerollClicked);
}

void UMA_ShopWidget_Dep::OnSoulCountChanged(int32 NewSoulCount)
{
	UpdateButtonStates(NewSoulCount);
}

// ─────────────────────────────────────────────────────────────
//  Button Handlers
// ─────────────────────────────────────────────────────────────

void UMA_ShopWidget_Dep::OnBuyClicked()
{
	if (!ShopNPC) return;
	if (ShopNPC->TryPurchaseCurrentOffer())
	{
		OwnerNPC->CloseNPC();
	}
}

void UMA_ShopWidget_Dep::OnRerollClicked()
{
	if (!ShopNPC) return;
	if (ShopNPC->TryReroll())
	{
		RefreshDisplay();
	}
}

// ─────────────────────────────────────────────────────────────
//  Display
// ─────────────────────────────────────────────────────────────

void UMA_ShopWidget_Dep::RefreshDisplay()
{
	if (!ShopNPC) return;

	const bool bHasOffer = ShopNPC->HasValidOffer();

	if (ItemNameText)
	{
		ItemNameText->SetText(bHasOffer
			? ShopNPC->GetCurrentOfferName()
			: FText::FromString(TEXT("재고 없음")));
	}

	if (ItemCostText)
	{
		ItemCostText->SetText(bHasOffer
			? FText::AsNumber(ShopNPC->GetCurrentOfferCost())
			: FText::GetEmpty());
	}

	if (RerollCostText)
	{
		RerollCostText->SetText(FText::AsNumber(ShopNPC->GetCurrentRerollCost()));
	}

	const int32 Souls = RunSubsystem ? RunSubsystem->GetTotalSouls() : 0;
	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(Souls));
	}

	UpdateButtonStates(Souls);
}

void UMA_ShopWidget_Dep::UpdateButtonStates(int32 CurrentSouls)
{
	if (!ShopNPC) return;

	BuyButton->SetIsEnabled(ShopNPC->HasValidOffer() && CurrentSouls >= ShopNPC->GetCurrentOfferCost());
	RerollButton->SetIsEnabled(CurrentSouls >= ShopNPC->GetCurrentRerollCost());
}
