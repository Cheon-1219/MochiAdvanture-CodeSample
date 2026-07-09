#include "Contents/MA_ShopRerollActor_Dep.h"

#include "Contents/MA_ShopManager_Dep.h"
#include "Player/MA_CharacterBase.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Components/WidgetComponent.h"

AMA_ShopRerollActor_Dep::AMA_ShopRerollActor_Dep()
{
}

void AMA_ShopRerollActor_Dep::SetRerollCost(int32 Cost, AMA_ShopManager_Dep* InManager)
{
	CachedRerollCost = Cost;
	Manager          = InManager;

	if (InfoWidgetComp->IsVisible())
	{
		ApplyCostToWidget();
	}
}

void AMA_ShopRerollActor_Dep::OnInteracted(AMA_CharacterBase* Player)
{
	if (!Manager) return;
	Manager->TryReroll();
}

void AMA_ShopRerollActor_Dep::ShowInfoWidget()
{
	Super::ShowInfoWidget(); // SetRewardInfo → SoulCostText 초기화
	ApplyCostToWidget();
}

void AMA_ShopRerollActor_Dep::ApplyCostToWidget()
{
	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetSoulCost(CachedRerollCost);
	}
}
