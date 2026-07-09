#include "Contents/MA_RunShopNPC.h"

#include "Blueprint/UserWidget.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/MA_CharacterBase.h"
#include "Room/MA_RoomRewardActor.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_RewardInfoWidget.h"
#include "UI/MA_RunShopWidget.h"
#include "Utility/MA_EffectFunctionLibrary.h"

namespace
{
	constexpr int32 MaxRunShopOfferCount = 7;

	FText GetShopStatDisplayName(EMA_PlayerStatType StatType)
	{
		return UEnum::GetDisplayValueAsText(StatType);
	}

	bool IsValidStatAmount(EMA_PlayerStatType StatType, float Amount)
	{
		if (StatType == EMA_PlayerStatType::ProjectileCount || StatType == EMA_PlayerStatType::Pierce)
		{
			return FMath::RoundToInt(Amount) != 0;
		}

		return !FMath::IsNearlyZero(Amount);
	}
}

AMA_RunShopNPC::AMA_RunShopNPC()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	SetRootComponent(InteractSphere);
	InteractSphere->SetSphereRadius(InteractSphereRadius);
	InteractSphere->SetCollisionProfileName(TEXT("Trigger"));

	InfoWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InfoWidgetComp"));
	InfoWidgetComp->SetupAttachment(InteractSphere);
	InfoWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	InfoWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoWidgetComp->SetVisibility(false);

	ShopDisplayName = FText::FromString(TEXT("Shop"));
	ShopDescription = FText::FromString(TEXT("Choose an item to buy."));

	InteractInfo.ItemName = FText::FromString(TEXT("Shop"));
	InteractInfo.Description = FText::FromString(TEXT("Buy rewards and stat upgrades."));
	InteractInfo.InteractHint = FText::FromString(TEXT("E"));
	InteractInfo.Rarity = EMA_RewardRarity::Shop;

	AvailableRewardRarityWeights.Add(EMA_RewardRarity::Common, 60.f);
	AvailableRewardRarityWeights.Add(EMA_RewardRarity::Rare, 30.f);
	AvailableRewardRarityWeights.Add(EMA_RewardRarity::Epic, 10.f);

	RewardRarityCosts.Add(EMA_RewardRarity::Common, 10);
	RewardRarityCosts.Add(EMA_RewardRarity::Rare, 25);
	RewardRarityCosts.Add(EMA_RewardRarity::Epic, 50);
	RewardRarityCosts.Add(EMA_RewardRarity::Legendary, 80);
	RewardRarityCosts.Add(EMA_RewardRarity::Bind, 35);
	RewardRarityCosts.Add(EMA_RewardRarity::Heal, 15);
	RewardRarityCosts.Add(EMA_RewardRarity::Curse, 10);
	RewardRarityCosts.Add(EMA_RewardRarity::Shop, 40);

	SmallStatCandidates = {
		{ EMA_PlayerStatType::MaxHealth, 10.f },
		{ EMA_PlayerStatType::Damage, 2.f },
		{ EMA_PlayerStatType::AttackSpeed, 0.1f },
		{ EMA_PlayerStatType::ProjectileSpeed, 100.f },
		{ EMA_PlayerStatType::Range, 100.f },
		{ EMA_PlayerStatType::MaxSpeed, 25.f }
	};

	LargeStatCandidates = {
		{ EMA_PlayerStatType::MaxHealth, 25.f },
		{ EMA_PlayerStatType::Damage, 5.f },
		{ EMA_PlayerStatType::AttackSpeed, 0.2f },
		{ EMA_PlayerStatType::ProjectileSpeed, 250.f },
		{ EMA_PlayerStatType::Range, 250.f },
		{ EMA_PlayerStatType::MaxSpeed, 50.f }
	};

	SmallStatOfferNameFormat = FText::FromString(TEXT("Small {0} Boost"));
	LargeStatOfferNameFormat = FText::FromString(TEXT("Large {0} Boost"));
}

void AMA_RunShopNPC::BeginPlay()
{
	Super::BeginPlay();

	InteractCCTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantRotate.Shop"));
	InteractSphere->SetSphereRadius(InteractSphereRadius);

	if (InfoWidgetClass)
	{
		InfoWidgetComp->SetWidgetClass(InfoWidgetClass);
		InfoWidgetComp->InitWidget();
		RefreshInfoWidget();
	}

	InteractSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_RunShopNPC::OnSphereBeginOverlap);
	InteractSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_RunShopNPC::OnSphereEndOverlap);
	RegisterInitialOverlappingPlayer();
}

void AMA_RunShopNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_RunShopNPC::HandleRoomTransitionCleanup_Implementation()
{
	CloseShop(false);
	HideInfoWidget();
	Destroy();
}

bool AMA_RunShopNPC::GetOffer(int32 OfferIndex, FMA_RunShopOffer& OutOffer) const
{
	if (!Offers.IsValidIndex(OfferIndex))
	{
		OutOffer = FMA_RunShopOffer();
		return false;
	}

	OutOffer = Offers[OfferIndex];
	return true;
}

bool AMA_RunShopNPC::CanPurchaseOffer(int32 OfferIndex, AMA_CharacterBase* Player) const
{
	if (!Offers.IsValidIndex(OfferIndex) || Offers[OfferIndex].bSoldOut || !IsValid(Player))
	{
		return false;
	}

	const FMA_RunShopOffer& Offer = Offers[OfferIndex];
	if (Offer.OfferType == EMA_RunShopOfferType::None)
	{
		return false;
	}

	if (Offer.OfferType == EMA_RunShopOfferType::Reward && !Offer.Reward.IsValid())
	{
		return false;
	}

	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GI = Player->GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	return RunSubsystem && RunSubsystem->GetTotalSouls() >= Offer.Cost;
}

bool AMA_RunShopNPC::PurchaseOffer(int32 OfferIndex, AMA_CharacterBase* Player)
{
	if (!CanPurchaseOffer(OfferIndex, Player))
	{
		return false;
	}

	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GI = Player->GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	}

	if (!RunSubsystem)
	{
		return false;
	}

	FMA_RunShopOffer& Offer = Offers[OfferIndex];
	if (Offer.Cost > 0 && !RunSubsystem->SpendSouls(Offer.Cost))
	{
		return false;
	}

	bool bPurchased = false;
	if (Offer.OfferType == EMA_RunShopOfferType::Reward)
	{
		FMA_RewardItemInfo GrantedInfo;
		bPurchased = UMA_EffectFunctionLibrary::GrantResolvedRewardToPlayer(Player, Offer.Reward, GrantedInfo);
	}
	else if (Offer.OfferType == EMA_RunShopOfferType::Stat)
	{
		if (AMA_PlayerStateBase* PlayerState = Player->GetMAPlayerState())
		{
			PlayerState->AddStatModifier(Offer.StatModifier);
			bPurchased = true;
		}
	}

	if (!bPurchased)
	{
		if (Offer.Cost > 0)
		{
			RunSubsystem->AddSouls(Offer.Cost);
		}
		return false;
	}

	Offer.bSoldOut = true;
	return true;
}

void AMA_RunShopNPC::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_RunShopNPC::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UnregisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_RunShopNPC::RegisterInitialOverlappingPlayer()
{
	if (!InteractSphere)
	{
		return;
	}

	InteractSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	InteractSphere->GetOverlappingActors(OverlappingActors, AMA_CharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(Actor)))
		{
			return;
		}
	}
}

bool AMA_RunShopNPC::RegisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || !Player->IsLocallyControlled())
	{
		return false;
	}

	if (Player == OverlappingPlayer)
	{
		return true;
	}

	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}

	OverlappingPlayer = Player;
	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		InteractHandle = PC->OnInteract.AddUObject(this, &AMA_RunShopNPC::OnPlayerInteract);
	}

	ShowInfoWidget();
	return true;
}

void AMA_RunShopNPC::UnregisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || Player != OverlappingPlayer)
	{
		return;
	}

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		if (InteractHandle.IsValid())
		{
			PC->OnInteract.Remove(InteractHandle);
		}
	}

	InteractHandle.Reset();
	OverlappingPlayer = nullptr;
	HideInfoWidget();
}

void AMA_RunShopNPC::OnPlayerInteract()
{
	if (ShopWidget && ShopWidget->IsInViewport())
	{
		CloseShop();
		return;
	}

	AMA_CharacterBase* Player = OverlappingPlayer.Get();
	if (!IsValid(Player))
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			Player = Cast<AMA_CharacterBase>(PC->GetPawn());
		}
	}

	OpenShop(Player);
}

void AMA_RunShopNPC::OpenShop(AMA_CharacterBase* Player)
{
	if (!IsValid(Player) || !ShopWidgetClass)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (!PC)
	{
		return;
	}

	EnsureOffersGenerated(Player);

	if (!ShopWidget)
	{
		ShopWidget = CreateWidget<UMA_RunShopWidget>(PC, ShopWidgetClass);
		if (!ShopWidget)
		{
			return;
		}
		ShopWidget->InitializeShop(this, Player);
	}
	else
	{
		ShopWidget->InitializeShop(this, Player);
	}

	ShopWidget->AddToViewport(100);
	HideInfoWidget();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ShopWidget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
	PC->FlushPressedKeys();

	InteractingPlayer = Player;
	InteractingPlayer->AddRuntimeTag(InteractCCTag);
}

void AMA_RunShopNPC::CloseShop(bool bShowInteractWidget)
{
	if (ShopWidget && ShopWidget->IsInViewport())
	{
		ShopWidget->RemoveFromParent();
	}

	if (InteractingPlayer)
	{
		InteractingPlayer->RemoveRuntimeTag(InteractCCTag);
		InteractingPlayer = nullptr;
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (AMA_PlayerControllerBase* MAPlayerController = Cast<AMA_PlayerControllerBase>(PC))
		{
			MAPlayerController->ApplyDefaultInputMode();
		}
		else
		{
			PC->SetShowMouseCursor(true);
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			PC->SetInputMode(InputMode);
		}
		PC->FlushPressedKeys();
	}

	if (bShowInteractWidget && OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

void AMA_RunShopNPC::RefreshInfoWidget()
{
	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetRewardInfo(InteractInfo);
		Widget->SetReadyToCollect(true);
	}
}

void AMA_RunShopNPC::ShowInfoWidget()
{
	if (!InfoWidgetClass)
	{
		return;
	}

	RefreshInfoWidget();
	InfoWidgetComp->SetVisibility(true);
}

void AMA_RunShopNPC::HideInfoWidget()
{
	InfoWidgetComp->SetVisibility(false);
}

void AMA_RunShopNPC::EnsureOffersGenerated(AMA_CharacterBase* Player)
{
	if (bOffersGenerated)
	{
		return;
	}

	Offers.Reset();
	TSet<TSoftClassPtr<AMA_RoomRewardActor>> PickedRewardClasses;

	for (int32 Index = 0; CanAddOffer() && Index < AvailableRewardOfferCount; ++Index)
	{
		GenerateRewardOffer(Player, AvailableRewardRarityWeights, PickedRewardClasses);
	}

	if (CanAddOffer())
	{
		GenerateStatOffer(SmallStatCandidates, SmallStatCost, SmallStatDisplayRarity, SmallStatOfferNameFormat);
	}
	if (CanAddOffer())
	{
		GenerateStatOffer(LargeStatCandidates, LargeStatCost, LargeStatDisplayRarity, LargeStatOfferNameFormat);
	}

	for (int32 Index = 0; CanAddOffer() && Index < ShopRewardOfferCount; ++Index)
	{
		GenerateFixedRarityRewardOffer(Player, EMA_RewardRarity::Shop, PickedRewardClasses);
	}

	bOffersGenerated = true;
}

bool AMA_RunShopNPC::GenerateRewardOffer(AMA_CharacterBase* Player, const TMap<EMA_RewardRarity, float>& RarityWeights,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>& InOutPickedRewardClasses)
{
	if (!CanAddOffer())
	{
		return false;
	}

	for (int32 Attempt = 0; Attempt < FMath::Max(OfferGenerationAttemptsPerSlot, 1); ++Attempt)
	{
		const EMA_RewardRarity Rarity = PickRarityFromWeights(RarityWeights);
		if (Rarity == EMA_RewardRarity::None)
		{
			return false;
		}

		if (GenerateFixedRarityRewardOffer(Player, Rarity, InOutPickedRewardClasses))
		{
			return true;
		}
	}

	return false;
}

bool AMA_RunShopNPC::GenerateFixedRarityRewardOffer(AMA_CharacterBase* Player, EMA_RewardRarity Rarity,
	TSet<TSoftClassPtr<AMA_RoomRewardActor>>& InOutPickedRewardClasses)
{
	if (!CanAddOffer())
	{
		return false;
	}

	FMA_ResolvedReward Reward;
	if (!UMA_EffectFunctionLibrary::ResolveAvailableRewardForPlayerExcludingPicked(
		Player, Rarity, Reward, &InOutPickedRewardClasses))
	{
		return false;
	}

	FMA_RunShopOffer Offer;
	Offer.OfferType = EMA_RunShopOfferType::Reward;
	Offer.Reward = Reward;
	Offer.RewardInfo = Reward.RewardInfo;
	Offer.Cost = GetCostForRarity(Reward.RewardInfo.Rarity);
	Offers.Add(Offer);
	return true;
}

bool AMA_RunShopNPC::GenerateStatOffer(const TArray<FMA_RunShopStatCandidate>& Candidates, int32 Cost,
	EMA_RewardRarity DisplayRarity, const FText& NameFormat)
{
	if (!CanAddOffer())
	{
		return false;
	}

	TArray<FMA_RunShopStatCandidate> ValidCandidates;
	for (const FMA_RunShopStatCandidate& Candidate : Candidates)
	{
		if (IsValidStatAmount(Candidate.StatType, Candidate.Amount))
		{
			ValidCandidates.Add(Candidate);
		}
	}

	if (ValidCandidates.IsEmpty())
	{
		return false;
	}

	const FMA_RunShopStatCandidate Picked = ValidCandidates[FMath::RandRange(0, ValidCandidates.Num() - 1)];
	const FText StatName = GetShopStatDisplayName(Picked.StatType);

	FMA_RunShopOffer Offer;
	Offer.OfferType = EMA_RunShopOfferType::Stat;
	Offer.Cost = Cost;
	Offer.RewardInfo.ItemName = FText::Format(NameFormat.IsEmpty() ? FText::FromString(TEXT("{0} Boost")) : NameFormat, StatName);
	Offer.RewardInfo.Description = FText::Format(
		FText::FromString(TEXT("+{0} {1}")),
		FText::AsNumber(Picked.Amount),
		StatName);
	Offer.RewardInfo.Rarity = DisplayRarity;
	Offer.RewardInfo.InteractHint = FText::FromString(TEXT("Buy"));
	Offer.StatModifier = UMA_EffectFunctionLibrary::MakePlayerStatModifier(Picked.StatType, Picked.Amount);

	Offers.Add(Offer);
	return true;
}

EMA_RewardRarity AMA_RunShopNPC::PickRarityFromWeights(const TMap<EMA_RewardRarity, float>& RarityWeights) const
{
	float TotalWeight = 0.f;
	for (const TPair<EMA_RewardRarity, float>& Entry : RarityWeights)
	{
		if (Entry.Key != EMA_RewardRarity::None && Entry.Value > 0.f)
		{
			TotalWeight += Entry.Value;
		}
	}

	if (TotalWeight <= 0.f)
	{
		return EMA_RewardRarity::None;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	EMA_RewardRarity Fallback = EMA_RewardRarity::None;
	for (const TPair<EMA_RewardRarity, float>& Entry : RarityWeights)
	{
		if (Entry.Key == EMA_RewardRarity::None || Entry.Value <= 0.f)
		{
			continue;
		}

		Fallback = Entry.Key;
		Roll -= Entry.Value;
		if (Roll <= 0.f)
		{
			return Entry.Key;
		}
	}

	return Fallback;
}

int32 AMA_RunShopNPC::GetCostForRarity(EMA_RewardRarity Rarity) const
{
	if (const int32* Cost = RewardRarityCosts.Find(Rarity))
	{
		return FMath::Max(*Cost, 0);
	}

	return 0;
}

bool AMA_RunShopNPC::CanAddOffer() const
{
	return Offers.Num() < MaxRunShopOfferCount;
}
