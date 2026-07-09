#include "Contents/MA_ShopSlotActor_Dep.h"

#include "Room/MA_RoomRewardActor.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Components/WidgetComponent.h"
#include "Contents/MA_ShopManager_Dep.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Utility/MA_EffectFunctionLibrary.h"

AMA_ShopSlotActor_Dep::AMA_ShopSlotActor_Dep()
{
	RarityWeights.Add(EMA_RewardRarity::Heal,   30.f);
	RarityWeights.Add(EMA_RewardRarity::Common, 40.f);
	RarityWeights.Add(EMA_RewardRarity::Rare,   20.f);
	RarityWeights.Add(EMA_RewardRarity::Epic,   10.f);

	RarityCosts.Add(EMA_RewardRarity::Heal,   15);
	RarityCosts.Add(EMA_RewardRarity::Common, 10);
	RarityCosts.Add(EMA_RewardRarity::Rare,   25);
	RarityCosts.Add(EMA_RewardRarity::Epic,   50);
}

// ─────────────────────────────────────────────────────────────
//  Manager Interface
// ─────────────────────────────────────────────────────────────

void AMA_ShopSlotActor_Dep::AssignItem(TSoftClassPtr<AMA_RoomRewardActor> ItemClass, EMA_RewardRarity Rarity)
{
	ClearItem();

	TSubclassOf<AMA_RoomRewardActor> Loaded = ItemClass.LoadSynchronous();
	if (!Loaded) return;

	SpawnedItem = UMA_EffectFunctionLibrary::SpawnRewardActor(this, Loaded, GetActorTransform());
	if (!IsValid(SpawnedItem)) return;

	SpawnedItem->DisableOwnInteraction();
	SpawnedItem->SetReadyImmediately();

	const int32* CostPtr = RarityCosts.Find(Rarity);
	CurrentCost      = CostPtr ? *CostPtr : 0;
	CurrentItemClass = ItemClass;
	CurrentRarity    = Rarity;
	bHasItem         = true;

	// InfoWidget에 아이템 정보 + 구매 힌트 반영
	InteractInfo = SpawnedItem->GetRewardInfo();
	InteractInfo.InteractHint = FText::FromString(TEXT("E키로 구매"));

	// 플레이어가 이미 범위 안에 있으면 즉시 갱신
	if (OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

void AMA_ShopSlotActor_Dep::ClearItem()
{
	if (IsValid(SpawnedItem))
	{
		SpawnedItem->Destroy();
		SpawnedItem = nullptr;
	}

	bHasItem      = false;
	CurrentItemClass = nullptr;
	CurrentRarity    = EMA_RewardRarity::None;
	CurrentCost      = 0;

	HideInfoWidget();
}

// ─────────────────────────────────────────────────────────────
//  Interaction
// ─────────────────────────────────────────────────────────────

void AMA_ShopSlotActor_Dep::OnInteracted(AMA_CharacterBase* Player)
{
	if (!bHasItem) return;
	TryPurchase(Player);
}

void AMA_ShopSlotActor_Dep::ShowInfoWidget()
{
	if (!bHasItem) return;
	Super::ShowInfoWidget(); // SetRewardInfo 호출 → SoulCostText 초기화됨

	// 그 다음 Soul 비용을 별도 슬롯에 표시
	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetSoulCost(CurrentCost);
	}
}

bool AMA_ShopSlotActor_Dep::TryPurchase(AMA_CharacterBase* Player)
{
	if (!Player || !IsValid(SpawnedItem)) return false;

	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return false;

	if (!RunSub->SpendSouls(CurrentCost)) return false;

	// C++ 효과 적용 (스탯, 체력 회복, 태그/이펙트)
	SpawnedItem->ApplyEffectsTo(Player);

	// 수령 기록 (Heal 제외)
	if (CurrentRarity != EMA_RewardRarity::Heal)
	{
		SpawnedItem->NotifyRunSubsystemOfCollection(RunSub, SpawnedItem->GetClass(), Player);
	}

	// BP 이벤트 (아이템별 추가 연출)
	SpawnedItem->OnRewardGranted(Player);
	SpawnedItem->OnRewardActorCollected.Broadcast(SpawnedItem);

	// 아이템 액터 정리
	SpawnedItem->SetActorHiddenInGame(true);
	SpawnedItem->SetActorEnableCollision(false);
	SpawnedItem->SetLifeSpan(2.f);
	SpawnedItem = nullptr;

	bHasItem = false;
	HideInfoWidget();

	if (OwningManager)
	{
		OwningManager->OnSlotPurchased(this);
	}

	return true;
}
