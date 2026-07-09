#include "Room/MA_SealedRoomManager.h"

#include "Contents/MA_RewardItemPoolData.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Interface/MA_SealedRoomGateInterface.h"
#include "Room/MA_RoomRewardActor.h"
#include "Room/MA_SealedRoomActor.h"
#include "Subsystem/MA_RunSubsystem.h"

struct FSealedRoomRewardCandidate
{
	TSoftClassPtr<AMA_RoomRewardActor> Class;
	EMA_RewardRarity Rarity = EMA_RewardRarity::None;
};

AMA_SealedRoomManager::AMA_SealedRoomManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMA_SealedRoomManager::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	GenerateItemsForChoices();

	for (AMA_SealedRoomActor* Item : SealedRoomItems)
	{
		if (!IsValid(Item))
		{
			continue;
		}

		Item->OnSealedRoomItemSelected.RemoveDynamic(this, &AMA_SealedRoomManager::HandleSealedRoomItemSelected);
		Item->OnSealedRoomItemSelected.AddDynamic(this, &AMA_SealedRoomManager::HandleSealedRoomItemSelected);
		Item->SetChoiceActive(true);
	}
}

void AMA_SealedRoomManager::GenerateItemsForChoices()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	UMA_RewardItemPoolData* ItemPool = Settings ? Settings->RewardItemPool.LoadSynchronous() : nullptr;
	if (!ItemPool)
	{
		return;
	}

	TArray<FSealedRoomRewardCandidate> AllCandidates;
	for (const auto& Pair : ItemPool->ItemRarityMap)
	{
		const TSoftClassPtr<AMA_RoomRewardActor>& ItemClass = Pair.Key;
		const EMA_RewardRarity Rarity = Pair.Value;

		if (Rarity != EMA_RewardRarity::Heal && RunSubsystem && RunSubsystem->IsRewardUnavailable(ItemClass))
		{
			continue;
		}

		AllCandidates.Add({ ItemClass, Rarity });
	}

	TSet<TSoftClassPtr<AMA_RoomRewardActor>> AssignedThisRoom;
	for (AMA_SealedRoomActor* Item : SealedRoomItems)
	{
		if (!IsValid(Item))
		{
			continue;
		}

		const TMap<EMA_RewardRarity, float>& Weights = Item->GetRarityWeights();

		float TotalWeight = 0.f;
		TArray<TPair<FSealedRoomRewardCandidate, float>> WeightedPool;
		for (const FSealedRoomRewardCandidate& Candidate : AllCandidates)
		{
			if (AssignedThisRoom.Contains(Candidate.Class))
			{
				continue;
			}

			const float* WeightPtr = Weights.Find(Candidate.Rarity);
			const float Weight = WeightPtr ? *WeightPtr : 0.f;
			if (Weight <= 0.f)
			{
				continue;
			}

			WeightedPool.Add({ Candidate, Weight });
			TotalWeight += Weight;
		}

		if (WeightedPool.IsEmpty() || TotalWeight <= 0.f)
		{
			continue;
		}

		float Roll = FMath::FRandRange(0.f, TotalWeight);
		FSealedRoomRewardCandidate Picked = WeightedPool.Last().Key;
		for (const auto& Entry : WeightedPool)
		{
			Roll -= Entry.Value;
			if (Roll <= 0.f)
			{
				Picked = Entry.Key;
				break;
			}
		}

		Item->AssignReward(Picked.Class, Picked.Rarity);
		AssignedThisRoom.Add(Picked.Class);
	}
}

void AMA_SealedRoomManager::HandleSealedRoomItemSelected(AMA_SealedRoomActor* SelectedItem)
{
	if (bItemSelected)
	{
		return;
	}

	bItemSelected = true;

	// 선택되지 않은 아이템에는 만료 이벤트만 전달한다. 제거 연출은 각 BP가 처리한다.
	for (AMA_SealedRoomActor* Item : SealedRoomItems)
	{
		if (!IsValid(Item) || Item == SelectedItem)
		{
			continue;
		}

		Item->ExpireChoice();
	}

	if (IsValid(SealedRoomGateActor) && SealedRoomGateActor->GetClass()->ImplementsInterface(UMA_SealedRoomGateInterface::StaticClass()))
	{
		IMA_SealedRoomGateInterface::Execute_OpenSealedRoomGate(SealedRoomGateActor);
	}

	OnSealedRoomOpened(SelectedItem);
}
