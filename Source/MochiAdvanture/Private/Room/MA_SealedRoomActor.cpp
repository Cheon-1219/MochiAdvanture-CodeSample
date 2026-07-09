#include "Room/MA_SealedRoomActor.h"

#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Utility/MA_EffectFunctionLibrary.h"

AMA_SealedRoomActor::AMA_SealedRoomActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RarityWeights.Add(EMA_RewardRarity::Common, 40.f);
	RarityWeights.Add(EMA_RewardRarity::Rare, 20.f);
	RarityWeights.Add(EMA_RewardRarity::Epic, 10.f);
	RarityWeights.Add(EMA_RewardRarity::Origin, 5.f);
}

void AMA_SealedRoomActor::AssignReward(TSoftClassPtr<AMA_RoomRewardActor> ItemClass, EMA_RewardRarity Rarity)
{
	ClearReward();

	TSubclassOf<AMA_RoomRewardActor> Loaded = ItemClass.LoadSynchronous();
	if (!Loaded)
	{
		return;
	}

	SpawnedItem = UMA_EffectFunctionLibrary::SpawnRewardActor(this, Loaded, GetActorTransform());
	if (!IsValid(SpawnedItem))
	{
		return;
	}

	SpawnedItem->DisableOwnInteraction();
	SpawnedItem->SetReadyImmediately();

	CurrentItemClass = ItemClass;
	CurrentRarity = Rarity;
	bHasItem = true;

	InteractInfo = SpawnedItem->GetRewardInfo();
	if (!InfoWidgetClass)
	{
		InfoWidgetClass = SpawnedItem->GetRewardInfoWidgetClass();
		if (InfoWidgetClass && InfoWidgetComp)
		{
			InfoWidgetComp->SetWidgetClass(InfoWidgetClass.Get());
			InfoWidgetComp->InitWidget();
		}
	}
	RefreshInfoWidget();

	if (OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

void AMA_SealedRoomActor::ClearReward()
{
	if (IsValid(SpawnedItem))
	{
		SpawnedItem->Destroy();
		SpawnedItem = nullptr;
	}

	CurrentItemClass = nullptr;
	CurrentRarity = EMA_RewardRarity::None;
	bHasItem = false;
	HideInfoWidget();
}

void AMA_SealedRoomActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearReward();
	Super::EndPlay(EndPlayReason);
}

void AMA_SealedRoomActor::SetChoiceActive(bool bActive)
{
	SetActorHiddenInGame(!bActive);
	SetActorEnableCollision(bActive);

	if (InfoSphere)
	{
		InfoSphere->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}

	if (!bActive && InfoWidgetComp)
	{
		InfoWidgetComp->SetVisibility(false);
	}

	if (IsValid(SpawnedItem))
	{
		SpawnedItem->SetActorHiddenInGame(!bActive);
	}
}

void AMA_SealedRoomActor::ExpireChoice()
{
	if (bSelected)
	{
		return;
	}

	if (IsValid(SpawnedItem))
	{
		SpawnedItem->ExpireReward();
		SpawnedItem = nullptr;
	}

	bHasItem = false;
	HideInfoWidget();
	SetActorEnableCollision(false);
	Destroy();
}

void AMA_SealedRoomActor::OnInteracted(AMA_CharacterBase* Player)
{
	if (bSelected || !bHasItem || !IsValid(Player))
	{
		return;
	}

	if (!GrantRewardTo(Player))
	{
		return;
	}

	bSelected = true;
	OnSealedRoomItemSelectedEvent(Player);
	OnSealedRoomItemSelected.Broadcast(this);
}

void AMA_SealedRoomActor::ShowInfoWidget()
{
	if (!bHasItem)
	{
		return;
	}

	Super::ShowInfoWidget();
}

bool AMA_SealedRoomActor::GrantRewardTo(AMA_CharacterBase* Player)
{
	if (!IsValid(Player) || !IsValid(SpawnedItem))
	{
		return false;
	}

	SpawnedItem->ApplyEffectsTo(Player);

	if (CurrentRarity != EMA_RewardRarity::Heal)
	{
		if (UGameInstance* GI = Player->GetGameInstance())
		{
			if (UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>())
			{
				SpawnedItem->NotifyRunSubsystemOfCollection(RunSub, CurrentItemClass, Player);
			}
		}
	}

	SpawnedItem->OnRewardGranted(Player);
	SpawnedItem->OnRewardActorCollected.Broadcast(SpawnedItem);
	SpawnedItem->SetActorHiddenInGame(true);
	SpawnedItem->SetActorEnableCollision(false);
	SpawnedItem->SetLifeSpan(2.f);
	SpawnedItem = nullptr;

	bHasItem = false;
	HideInfoWidget();

	return true;
}
