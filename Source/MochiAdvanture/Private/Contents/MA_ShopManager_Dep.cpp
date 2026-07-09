#include "Contents/MA_ShopManager_Dep.h"

#include "Contents/MA_ShopSlotActor_Dep.h"
#include "Contents/MA_ShopRerollActor_Dep.h"
#include "Contents/MA_RewardItemPoolData.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Room/MA_RoomRewardActor.h"

// 아이템 풀에서 뽑힌 후보 항목.
struct FShopCandidate
{
	TSoftClassPtr<AMA_RoomRewardActor> Class;
	EMA_RewardRarity                   Rarity;
};

AMA_ShopManager_Dep::AMA_ShopManager_Dep()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMA_ShopManager_Dep::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	CurrentRerollCost = BaseRerollCost;
	InitializeShop();
}

void AMA_ShopManager_Dep::InitializeShop()
{
	// 슬롯에 자신을 등록
	for (AMA_ShopSlotActor_Dep* Slot : Slots)
	{
		if (Slot) Slot->SetOwningManager(this);
	}

	PreviousRoundClasses.Empty();
	GenerateItemsForSlots();

	if (RerollActor)
	{
		RerollActor->SetRerollCost(CurrentRerollCost, this);
	}
}

// ─────────────────────────────────────────────────────────────
//  Reroll
// ─────────────────────────────────────────────────────────────

bool AMA_ShopManager_Dep::TryReroll()
{
	if (!RunSubsystem) return false;
	if (!RunSubsystem->SpendSouls(CurrentRerollCost)) return false;

	PreviousRoundClasses = CurrentRoundClasses;
	CurrentRerollCost   *= 2;

	for (AMA_ShopSlotActor_Dep* Slot : Slots)
	{
		if (Slot) Slot->ClearItem();
	}

	GenerateItemsForSlots();

	if (RerollActor)
	{
		RerollActor->SetRerollCost(CurrentRerollCost, this);
	}

	return true;
}

void AMA_ShopManager_Dep::OnSlotPurchased(AMA_ShopSlotActor_Dep* /*Slot*/)
{
	// 필요 시 여기에 추가 처리 (예: 전체 슬롯 소진 시 특수 이벤트 등)
}

// ─────────────────────────────────────────────────────────────
//  Item Generation
// ─────────────────────────────────────────────────────────────

void AMA_ShopManager_Dep::GenerateItemsForSlots()
{
	if (!RunSubsystem) return;

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	UMA_RewardItemPoolData* ItemPool = Settings ? Settings->RewardItemPool.LoadSynchronous() : nullptr;
	if (!ItemPool) return;

	// 전체 유효 후보 수집: 획득 불가능 상태거나 직전 라운드 아이템은 제외
	TArray<FShopCandidate> AllCandidates;
	for (const auto& Pair : ItemPool->ItemRarityMap)
	{
		const TSoftClassPtr<AMA_RoomRewardActor>& ItemClass = Pair.Key;
		const EMA_RewardRarity                    Rarity    = Pair.Value;

		if (PreviousRoundClasses.Contains(ItemClass)) continue;
		if (Rarity != EMA_RewardRarity::Heal && RunSubsystem->IsRewardUnavailable(ItemClass)) continue;

		AllCandidates.Add({ ItemClass, Rarity });
	}

	CurrentRoundClasses.Empty();
	TSet<TSoftClassPtr<AMA_RoomRewardActor>> AssignedThisRound;

	for (AMA_ShopSlotActor_Dep* Slot : Slots)
	{
		if (!Slot) continue;

		const TMap<EMA_RewardRarity, float>& Weights = Slot->GetRarityWeights();

		// 이번 라운드에서 이미 배정된 아이템 제외 후, 먼저 등급 가중치로 등급을 고른다.
		float TotalRarityWeight = 0.f;
		TArray<TPair<EMA_RewardRarity, float>> WeightedRarities;

		for (const TPair<EMA_RewardRarity, float>& WeightEntry : Weights)
		{
			const EMA_RewardRarity Rarity = WeightEntry.Key;
			const float Weight = WeightEntry.Value;
			if (Weight <= 0.f)
			{
				continue;
			}

			bool bHasCandidateOfRarity = false;
			for (const FShopCandidate& C : AllCandidates)
			{
				if (C.Rarity == Rarity && !AssignedThisRound.Contains(C.Class))
				{
					bHasCandidateOfRarity = true;
					break;
				}
			}

			if (!bHasCandidateOfRarity)
			{
				continue;
			}

			WeightedRarities.Add({ Rarity, Weight });
			TotalRarityWeight += Weight;
		}

		if (WeightedRarities.IsEmpty() || TotalRarityWeight <= 0.f) continue;

		float RarityRoll = FMath::FRandRange(0.f, TotalRarityWeight);
		EMA_RewardRarity PickedRarity = WeightedRarities.Last().Key; // 부동소수점 폴백

		for (const auto& Entry : WeightedRarities)
		{
			RarityRoll -= Entry.Value;
			if (RarityRoll <= 0.f)
			{
				PickedRarity = Entry.Key;
				break;
			}
		}

		TArray<FShopCandidate> RarityCandidates;
		for (const FShopCandidate& C : AllCandidates)
		{
			if (C.Rarity == PickedRarity && !AssignedThisRound.Contains(C.Class))
			{
				RarityCandidates.Add(C);
			}
		}

		if (RarityCandidates.IsEmpty()) continue;

		const FShopCandidate Picked = RarityCandidates[FMath::RandRange(0, RarityCandidates.Num() - 1)];

		Slot->AssignItem(Picked.Class, Picked.Rarity);
		AssignedThisRound.Add(Picked.Class);
		CurrentRoundClasses.Add(Picked.Class);
	}
}
