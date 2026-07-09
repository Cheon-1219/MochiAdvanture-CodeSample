#include "Room/MA_ActiveSkillRoomRewardActor.h"

#include "GameMode/MA_RunSystemSettings.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FTransform MakeActiveSkillRewardSpawnTransform(const AMA_CharacterBase* Character)
	{
		const FVector Origin = Character ? Character->GetActorLocation() : FVector::ZeroVector;
		const FVector2D RandomDir2D = FMath::RandPointInCircle(1.f).GetSafeNormal();
		const FVector Offset(RandomDir2D.X * 130.f, RandomDir2D.Y * 130.f, 35.f);
		return FTransform(FRotator::ZeroRotator, Origin + Offset);
	}
}

AMA_ActiveSkillRoomRewardActor::AMA_ActiveSkillRoomRewardActor()
{
	RewardInfo.RewardType = EMA_RewardItemType::Active;
	RewardInfo.Rarity = EMA_RewardRarity::Common;
	RewardInfo.InteractHint = NSLOCTEXT("MA_ActiveSkillRoomRewardActor", "InteractHint", "Interact: Equip / Hold: Soul");
}

AMA_ActiveSkillRoomRewardActor* AMA_ActiveSkillRoomRewardActor::SpawnActiveSkillRewardNearCharacter(
	AMA_CharacterBase* Character,
	TSubclassOf<UMA_ActiveSkill> InSkillClass,
	const FMA_RewardItemInfo& InRewardInfo,
	int32 InSkillLevel)
{
	if (!IsValid(Character) || !InSkillClass)
	{
		return nullptr;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	TSubclassOf<AMA_ActiveSkillRoomRewardActor> RewardClass = Settings
		? Settings->ActiveSkillRoomRewardActorClass.LoadSynchronous()
		: nullptr;
	if (!RewardClass)
	{
		RewardClass = StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_ActiveSkillRoomRewardActor* RewardActor = World->SpawnActor<AMA_ActiveSkillRoomRewardActor>(
		RewardClass,
		MakeActiveSkillRewardSpawnTransform(Character),
		SpawnParams);
	if (!IsValid(RewardActor))
	{
		return nullptr;
	}

	const int32 BaseSoulAmount = Settings
		? Settings->ActiveSkillRoomRewardSoulAmount
		: RewardActor->SoulConversionAmount;
	const int32 SkillLevel = FMath::Max(1, InSkillLevel);
	const int32 SoulAmount = FMath::Max(0, BaseSoulAmount) + UMA_ActiveSkillComponent::GetRefundSoulForLevel(SkillLevel);
	RewardActor->InitializeActiveSkillReward(InSkillClass, InRewardInfo, SoulAmount, SkillLevel);
	RewardActor->SetReadyImmediately();
	return RewardActor;
}

FMA_RewardItemInfo AMA_ActiveSkillRoomRewardActor::MakeRewardInfoForSkill(
	TSubclassOf<UMA_ActiveSkill> InSkillClass,
	const FMA_RewardItemInfo& InRewardInfo)
{
	FMA_RewardItemInfo Info = InRewardInfo;
	Info.RewardType = EMA_RewardItemType::Active;

	const UMA_ActiveSkill* SkillCDO = InSkillClass ? InSkillClass->GetDefaultObject<UMA_ActiveSkill>() : nullptr;
	if (!SkillCDO)
	{
		return Info;
	}

	if (Info.ItemName.IsEmpty())
	{
		Info.ItemName = SkillCDO->GetDisplayName();
	}
	if (Info.Description.IsEmpty())
	{
		Info.Description = SkillCDO->GetDescription();
	}
	if (Info.Icon.IsNull())
	{
		Info.Icon = SkillCDO->GetIconImage();
	}

	return Info;
}

void AMA_ActiveSkillRoomRewardActor::InitializeActiveSkillReward(
	TSubclassOf<UMA_ActiveSkill> InSkillClass,
	const FMA_RewardItemInfo& InRewardInfo,
	int32 InSoulConversionAmount,
	int32 InSkillLevel)
{
	ActiveSkillClass = InSkillClass;
	ActiveSkillLevel = FMath::Max(1, InSkillLevel);
	SoulConversionAmount = FMath::Max(0, InSoulConversionAmount);
	RewardInfo = MakeRewardInfoForSkill(ActiveSkillClass, InRewardInfo);
	if (RewardInfo.InteractHint.IsEmpty())
	{
		RewardInfo.InteractHint = NSLOCTEXT("MA_ActiveSkillRoomRewardActor", "InteractHint", "Interact: Equip / Hold: Soul");
	}
	MarkResolvedRewardInfoDirty();
	RefreshActiveSkillRewardInfo();
}

void AMA_ActiveSkillRoomRewardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RewardInfo = MakeRewardInfoForSkill(ActiveSkillClass, RewardInfo);
	MarkResolvedRewardInfoDirty();
}

void AMA_ActiveSkillRoomRewardActor::BeginPlay()
{
	Super::BeginPlay();
	RefreshActiveSkillRewardInfo();
}

void AMA_ActiveSkillRoomRewardActor::OnInteractHeld(AMA_CharacterBase* Player, float HeldDuration)
{
	ConvertActiveSkillRewardToSoul(Player);
}

void AMA_ActiveSkillRoomRewardActor::HandleSoulConvertRequested()
{
	ConvertActiveSkillRewardToSoul(nullptr);
}

void AMA_ActiveSkillRoomRewardActor::RefreshActiveSkillRewardInfo()
{
	RewardInfo = MakeRewardInfoForSkill(ActiveSkillClass, RewardInfo);
	MarkResolvedRewardInfoDirty();

	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetRewardInfo(GetRewardInfo());
		Widget->OnSoulConvertRequested.RemoveDynamic(this, &AMA_ActiveSkillRoomRewardActor::HandleSoulConvertRequested);
		Widget->OnSoulConvertRequested.AddDynamic(this, &AMA_ActiveSkillRoomRewardActor::HandleSoulConvertRequested);
		Widget->SetSoulConvertInfo(SoulConversionAmount, SoulConversionAmount > 0);
	}
}

bool AMA_ActiveSkillRoomRewardActor::ConvertActiveSkillRewardToSoul(AMA_CharacterBase* Player)
{
	if (bCollected || !bReadyToCollect || bPendingActiveSkillReplacement || SoulConversionAmount <= 0 || RewardInfo.RewardType != EMA_RewardItemType::Active)
	{
		return false;
	}

	AMA_CharacterBase* Collector = Player;
	if (!Collector)
	{
		APlayerController* FirstPlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		Collector = Cast<AMA_CharacterBase>(FirstPlayerController ? FirstPlayerController->GetPawn() : nullptr);
	}
	if (!IsValid(Collector))
	{
		return false;
	}

	if (UGameInstance* GameInstance = Collector->GetGameInstance())
	{
		if (UMA_RunSubsystem* RunSubsystem = GameInstance->GetSubsystem<UMA_RunSubsystem>())
		{
			RunSubsystem->AddSouls(SoulConversionAmount);
			FinishCollectReward(Collector, false, false);
			Destroy();
			return true;
		}
	}

	return false;
}
