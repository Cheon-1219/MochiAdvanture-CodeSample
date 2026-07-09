// DEPRECATED: 더 이상 사용되지 않는 클래스입니다. 더미 데이터 보존용.
#include "Contents/MA_ShopNPC_Dep.h"

#include "Contents/MA_RewardItemPoolData.h"
#include "Room/MA_RoomRewardActor.h"
#include "Room/MA_RoomAnchor.h"
#include "GameMode/MA_RunGameMode.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Subsystem/MA_RunSubsystem.h"

AMA_ShopNPC_Dep::AMA_ShopNPC_Dep()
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
//  Public API
// ─────────────────────────────────────────────────────────────

void AMA_ShopNPC_Dep::InitForNewVisit()
{
	CurrentRerollCost = BaseRerollCost;
	LastOfferClass    = nullptr;
	GenerateOffer();
}

bool AMA_ShopNPC_Dep::TryPurchaseCurrentOffer()
{
	if (!HasValidOffer()) return false;

	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return false;

	const int32* CostPtr = RarityCosts.Find(CurrentOfferRarity);
	const int32 Cost = CostPtr ? *CostPtr : 0;
	if (Cost <= 0) return false;

	if (!RunSub->SpendSouls(Cost)) return false;

	TSubclassOf<AMA_RoomRewardActor> RewardClass = CurrentOfferClass.LoadSynchronous();
	if (!RewardClass) { RunSub->AddSouls(Cost); return false; }

	AMA_RunGameMode* GameMode = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode());
	if (!GameMode) { RunSub->AddSouls(Cost); return false; }

	AMA_RoomAnchor* Anchor = GameMode->GetCurrentRoomAnchor();
	if (!Anchor) { RunSub->AddSouls(Cost); return false; }

	const TArray<FTransform> SpawnTransforms = { Anchor->GetActorTransform() };
	SpawnedItems.SetNum(SpawnTransforms.Num());

	int32 SlotIdx = INDEX_NONE;
	for (int32 i = 0; i < SpawnedItems.Num(); ++i)
	{
		if (!SpawnedItems[i].IsValid() || SpawnedItems[i]->IsCollected())
		{
			SlotIdx = i;
			break;
		}
	}

	if (SlotIdx == INDEX_NONE) { RunSub->AddSouls(Cost); return false; }

	AMA_RoomRewardActor* Spawned =
		GetWorld()->SpawnActor<AMA_RoomRewardActor>(RewardClass, SpawnTransforms[SlotIdx]);

	if (IsValid(Spawned))
	{
		SpawnedItems[SlotIdx] = Spawned;
		LastOfferClass  = CurrentOfferClass;
		CurrentOfferClass = nullptr;
	}

	return true;
}

bool AMA_ShopNPC_Dep::TryReroll()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return false;

	if (!RunSub->SpendSouls(CurrentRerollCost)) return false;

	LastOfferClass    = CurrentOfferClass;
	CurrentRerollCost *= 2;
	GenerateOffer();
	return true;
}

FText AMA_ShopNPC_Dep::GetCurrentOfferName() const
{
	if (!HasValidOffer()) return FText::GetEmpty();

	TSubclassOf<AMA_RoomRewardActor> LoadedClass = CurrentOfferClass.LoadSynchronous();
	if (!LoadedClass) return FText::GetEmpty();

	const AMA_RoomRewardActor* CDO = GetDefault<AMA_RoomRewardActor>(LoadedClass);
	if (!CDO) return FText::GetEmpty();

	return CDO->GetRewardInfo().ItemName;
}

int32 AMA_ShopNPC_Dep::GetCurrentOfferCost() const
{
	if (!HasValidOffer()) return 0;
	const int32* CostPtr = RarityCosts.Find(CurrentOfferRarity);
	return CostPtr ? *CostPtr : 0;
}

bool AMA_ShopNPC_Dep::HasValidOffer() const
{
	return !CurrentOfferClass.IsNull();
}

// ─────────────────────────────────────────────────────────────
//  Internal
// ─────────────────────────────────────────────────────────────

void AMA_ShopNPC_Dep::GenerateOffer()
{
	CurrentOfferClass  = nullptr;
	CurrentOfferRarity = EMA_RewardRarity::None;

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	UMA_RewardItemPoolData* ItemPool = Settings ? Settings->RewardItemPool.LoadSynchronous() : nullptr;
	if (!ItemPool) return;

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return;

	struct FWeightedEntry
	{
		TSoftClassPtr<AMA_RoomRewardActor> Class;
		EMA_RewardRarity                   Rarity;
		float                              Weight;
	};
	TArray<FWeightedEntry> WeightedPool;

	for (const auto& Pair : ItemPool->ItemRarityMap)
	{
		const EMA_RewardRarity                   Rarity    = Pair.Value;
		const TSoftClassPtr<AMA_RoomRewardActor>& ItemClass = Pair.Key;

		if (ItemClass == LastOfferClass) continue;
		if (Rarity != EMA_RewardRarity::Heal && RunSub->IsRewardUnavailable(ItemClass)) continue;

		const float* WeightPtr = RarityWeights.Find(Rarity);
		const float  Weight    = WeightPtr ? *WeightPtr : 0.f;
		if (Weight <= 0.f) continue;

		WeightedPool.Add({ ItemClass, Rarity, Weight });
	}

	if (WeightedPool.IsEmpty()) return;

	float TotalWeight = 0.f;
	for (const auto& Entry : WeightedPool) TotalWeight += Entry.Weight;

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (const auto& Entry : WeightedPool)
	{
		Roll -= Entry.Weight;
		if (Roll <= 0.f)
		{
			CurrentOfferClass  = Entry.Class;
			CurrentOfferRarity = Entry.Rarity;
			return;
		}
	}

	// 부동소수점 엣지 케이스 폴백
	CurrentOfferClass  = WeightedPool.Last().Class;
	CurrentOfferRarity = WeightedPool.Last().Rarity;
}
