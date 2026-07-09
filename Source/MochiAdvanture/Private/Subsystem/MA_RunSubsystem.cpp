#include "Subsystem/MA_RunSubsystem.h"

#include "GameMode/MA_RunSystemSettings.h"
#include "Contents/MA_ElementVisualData.h"
#include "Contents/MA_RewardGrantUtils.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"
#include "Contents/MA_SetEffectDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Data/MA_CharacterSelectionData.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Room/MA_RoomRewardActor.h"
#include "Run/MA_ExperienceLevelDataAsset.h"
#include "Run/MA_LevelUpStatDataAsset.h"
#include "Run/MA_RunCurseDataAsset.h"
#include "Run/MA_RoomExitOfferGenerationData.h"
#include "Run/MA_RunMapGenerationData.h"
#include "Run/MA_RunMapGenerator.h"
#include "TimerManager.h"
#include "UI/MA_PlayerHUD.h"

void UMA_RunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadRoomPoolData();
	LoadRunMapGenerationData();
	LoadRoomExitOfferGenerationData();
	LoadRunCurseData();
	LoadExperienceLevelData();
	LoadLevelUpStatData();
	LoadSetEffectData();
	RunMapGenerator = NewObject<UMA_RunMapGenerator>(this);
}

void UMA_RunSubsystem::Deinitialize()
{
	RunMapGenerator = nullptr;
	Super::Deinitialize();
}

// ─────────────────────────────────────────────────────────────
//  Run Control
// ─────────────────────────────────────────────────────────────

void UMA_RunSubsystem::StartNewRun(int32 InSeed)
{
	RunState = FRunState();
	RunMapData = FMA_RunMapData();
	SelectedCharacterData = nullptr;
	bSelectedCharacterEffectsApplied = false;
	RunState.Seed = InSeed;
	RunState.CurrentDepth = 0;
	RunState.RoomsCleared = 0;
	RunState.CurrentPhase = ERunPhase::First;
	RunState.CurrentRegionIndex = 0;
	RunState.CurrentRegionStartDepth = 0;

	RandomStream.Initialize(InSeed);

	UMA_CharacterSelectionData* DefaultCharacterData = nullptr;
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		DefaultCharacterData = Settings->DefaultCharacterSelectionData.LoadSynchronous();
	}
	SetSelectedCharacterInternal(DefaultCharacterData, /*bEffectsApplied=*/false);
	BroadcastExperienceChanged();
}

bool UMA_RunSubsystem::GenerateStartRoom(FGeneratedRoomResult& OutResult)
{
	OutResult = FGeneratedRoomResult();

	if (!IsValid(RoomExitOfferGenerationData))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] GenerateStartRoom: RoomExitOfferGenerationData가 없습니다."));
		return false;
	}

	const ERoomType StartRoomType = RoomExitOfferGenerationData->GetRegionStartRoomType(RunState.CurrentRegionIndex);
	FRoomDefinition StartRoom;
	if (!PickRoomDefinitionForDirectOffer(StartRoomType, RunState.CurrentRegionStartDepth, StartRoom, /*bAllowZeroWeightFallback=*/true))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] GenerateStartRoom: 시작 방 타입 '%s'에 맞는 RoomPool 후보가 없습니다. RoomPoolData와 Progression 설정을 확인하세요."),
			*UEnum::GetValueAsString(StartRoomType));
		return false;
	}

	OutResult.Room = StartRoom;
	OutResult.NodeID = INDEX_NONE;
	OutResult.AbsoluteDepth = RunState.CurrentRegionStartDepth;
	OutResult.RegionIndex = RunState.CurrentRegionIndex;
	return true;
}

void UMA_RunSubsystem::NotifyRoomCleared()
{
	RunState.RoomsCleared++;
	OnRoomsClearedChanged.Broadcast(RunState.RoomsCleared);
}

void UMA_RunSubsystem::AddCurseStack(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	const int32 OldCurseStack = RunState.CurseStack;
	const int32 MaxCurseStack = IsValid(RunCurseData)
		? FMath::Max(0, RunCurseData->MaxCurseStack)
		: MAX_int32;

	RunState.CurseStack = FMath::Clamp(RunState.CurseStack + Amount, 0, MaxCurseStack);
	if (RunState.CurseStack != OldCurseStack)
	{
		OnCurseStackChanged.Broadcast(RunState.CurseStack);
	}
}

void UMA_RunSubsystem::AddCurseForRoomType(ERoomType RoomType)
{
	int32 StackGain = 0;
	if (IsValid(RunCurseData))
	{
		StackGain = RunCurseData->GetStackGainForRoomType(RoomType);
	}
	else
	{
		StackGain = RoomType == ERoomType::Combat ? 1 : (RoomType == ERoomType::Elite ? 2 : 0);
	}

	AddCurseStack(StackGain);
}

bool UMA_RunSubsystem::RollCurseEnhancement(FMA_RunCurseEnhancement& OutEnhancement)
{
	OutEnhancement = FMA_RunCurseEnhancement();
	OutEnhancement.CurseStack = RunState.CurseStack;

	if (!IsValid(RunCurseData))
	{
		return false;
	}

	const float EnhancementChance = RunCurseData->GetEnhancementChanceForStack(RunState.CurseStack);
	OutEnhancement.EnhancementChance = EnhancementChance;
	if (EnhancementChance <= 0.f || FMath::FRand() > EnhancementChance)
	{
		return false;
	}

	OutEnhancement.bEnhanced = true;
	OutEnhancement.HealthMultiplier = FMath::Max(0.01f, RunCurseData->HealthMultiplier);
	OutEnhancement.DamageMultiplier = FMath::Max(0.01f, RunCurseData->DamageMultiplier);
	OutEnhancement.ScaleMultiplier = FMath::Max(0.01f, RunCurseData->ScaleMultiplier);
	OutEnhancement.SpeedMultiplier = FMath::Max(0.01f, RunCurseData->SpeedMultiplier);
	return true;
}

void UMA_RunSubsystem::AddSouls(int32 Amount)
{
	if (Amount <= 0) return;
	RunState.TotalSouls += Amount;
	OnSoulCountChanged.Broadcast(RunState.TotalSouls);
}

bool UMA_RunSubsystem::SpendSouls(int32 Amount)
{
	if (Amount <= 0 || RunState.TotalSouls < Amount) return false;
	RunState.TotalSouls -= Amount;
	OnSoulCountChanged.Broadcast(RunState.TotalSouls);
	return true;
}

void UMA_RunSubsystem::AddExperience(int32 Amount)
{
	if (Amount <= 0 || IsAtMaxExperienceLevel())
	{
		return;
	}

	int32 RemainingExperience = Amount;
	while (RemainingExperience > 0 && !IsAtMaxExperienceLevel())
	{
		const int32 RequiredExperience = GetRequiredExperienceForCurrentLevel();
		if (RequiredExperience <= 0)
		{
			break;
		}

		const int32 ExperienceNeeded = FMath::Max(0, RequiredExperience - RunState.CurrentExperience);
		const int32 AppliedExperience = FMath::Min(RemainingExperience, ExperienceNeeded);
		RunState.CurrentExperience += AppliedExperience;
		RunState.TotalExperience += AppliedExperience;
		RemainingExperience -= AppliedExperience;

		if (RunState.CurrentExperience < RequiredExperience)
		{
			break;
		}

		RunState.CurrentExperience = 0;
		RunState.PlayerLevel = FMath::Max(1, RunState.PlayerLevel + 1);
		if (IsValid(LevelUpStatData))
		{
			AddLevelUpStatPoints(LevelUpStatData->StatPointsPerLevel);
		}
		OnPlayerLevelChanged.Broadcast(RunState.PlayerLevel);
		QueuePlayerLevelUpMessage(RunState.PlayerLevel);
	}

	if (IsAtMaxExperienceLevel())
	{
		RunState.CurrentExperience = 0;
	}

	BroadcastExperienceChanged();
}

int32 UMA_RunSubsystem::GetRequiredExperienceForCurrentLevel() const
{
	return ResolveRequiredExperienceForLevel(RunState.PlayerLevel);
}

bool UMA_RunSubsystem::IsAtMaxExperienceLevel() const
{
	return IsMaxExperienceLevel(RunState.PlayerLevel);
}

int32 UMA_RunSubsystem::GetLevelUpStatRank(FGameplayTag StatTag) const
{
	return StatTag.IsValid() ? RunState.LevelUpStatRanks.FindRef(StatTag) : 0;
}

bool UMA_RunSubsystem::CanUpgradeLevelUpStat(FGameplayTag StatTag) const
{
	if (!IsValid(LevelUpStatData) || !StatTag.IsValid())
	{
		return false;
	}

	FMA_LevelUpStatEntry Entry;
	if (!LevelUpStatData->FindEntry(StatTag, Entry))
	{
		return false;
	}

	const int32 CurrentRank = GetLevelUpStatRank(StatTag);
	if (Entry.MaxRank > 0 && CurrentRank >= Entry.MaxRank)
	{
		return false;
	}

	return RunState.UnspentStatPoints >= FMath::Max(1, Entry.StatPointCost);
}

bool UMA_RunSubsystem::TryUpgradeLevelUpStat(FGameplayTag StatTag)
{
	if (!IsValid(LevelUpStatData) || !StatTag.IsValid())
	{
		return false;
	}

	FMA_LevelUpStatEntry Entry;
	if (!LevelUpStatData->FindEntry(StatTag, Entry))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUpStat] Entry not found: %s"), *StatTag.ToString());
		return false;
	}

	const int32 CurrentRank = GetLevelUpStatRank(StatTag);
	if (Entry.MaxRank > 0 && CurrentRank >= Entry.MaxRank)
	{
		return false;
	}

	const int32 Cost = FMath::Max(1, Entry.StatPointCost);
	if (RunState.UnspentStatPoints < Cost)
	{
		return false;
	}

	AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player))
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUpStat] Player character is missing. Stat=%s"), *StatTag.ToString());
		return false;
	}

	if (!ApplyLevelUpStatPayloads(Entry, Player))
	{
		return false;
	}

	RunState.UnspentStatPoints = FMath::Max(0, RunState.UnspentStatPoints - Cost);
	RunState.LevelUpStatRanks.FindOrAdd(StatTag) = CurrentRank + 1;

	OnLevelUpStatPointsChanged.Broadcast(RunState.UnspentStatPoints);
	OnLevelUpStatsChanged.Broadcast();
	return true;
}

int32 UMA_RunSubsystem::ResolveRequiredExperienceForLevel(int32 Level) const
{
	if (!IsValid(ExperienceLevelData))
	{
		return 0;
	}

	int32 RequiredExperience = 0;
	return ExperienceLevelData->GetRequiredExperienceForLevel(Level, RequiredExperience)
		? RequiredExperience
		: 0;
}

bool UMA_RunSubsystem::IsMaxExperienceLevel(int32 Level) const
{
	return !IsValid(ExperienceLevelData) || ExperienceLevelData->IsMaxLevel(Level);
}

void UMA_RunSubsystem::BroadcastExperienceChanged()
{
	OnExperienceChanged.Broadcast(
		RunState.PlayerLevel,
		RunState.CurrentExperience,
		GetRequiredExperienceForCurrentLevel(),
		IsAtMaxExperienceLevel());
}

void UMA_RunSubsystem::AddLevelUpStatPoints(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	RunState.UnspentStatPoints += Amount;
	OnLevelUpStatPointsChanged.Broadcast(RunState.UnspentStatPoints);
	OnLevelUpStatsChanged.Broadcast();
}

bool UMA_RunSubsystem::ApplyLevelUpStatPayloads(const FMA_LevelUpStatEntry& Entry, AMA_CharacterBase* Character)
{
	if (!IsValid(Character))
	{
		return false;
	}

	if (Entry.PayloadTokensPerRank.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUpStat] No payload tokens. Stat=%s"), *Entry.StatTag.ToString());
		return false;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardTokenPayloadDataAsset* TokenData = Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;
	if (!TokenData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUpStat] RewardTokenPayloadData is missing. Stat=%s"), *Entry.StatTag.ToString());
		return false;
	}

	bool bAppliedAnyPayload = false;
	for (const TPair<FGameplayTag, int32>& TokenPair : Entry.PayloadTokensPerRank)
	{
		const FGameplayTag& PayloadTokenTag = TokenPair.Key;
		const int32 PayloadCount = TokenPair.Value;
		if (!PayloadTokenTag.IsValid() || PayloadCount <= 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData->TokenPayloads.Find(PayloadTokenTag);
		if (!Payload)
		{
			UE_LOG(LogTemp, Warning, TEXT("[LevelUpStat] Payload token not found: %s Stat=%s"),
				*PayloadTokenTag.ToString(),
				*Entry.StatTag.ToString());
			continue;
		}

		MARewardGrantUtils::ApplyRewardPayloadToCharacter(Character, *Payload, PayloadCount);
		bAppliedAnyPayload = true;
	}

	return bAppliedAnyPayload;
}

void UMA_RunSubsystem::QueuePlayerLevelUpMessage(int32 NewLevel) const
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->PlayerLevelUpMessageFormat.IsEmpty())
	{
		return;
	}

	AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player))
	{
		return;
	}

	Player->ShowPlayerMessage(
		FText::Format(Settings->PlayerLevelUpMessageFormat, FText::AsNumber(FMath::Max(1, NewLevel))),
		Settings->PlayerLevelUpMessageColor);
}

void UMA_RunSubsystem::NotifyRewardCollected(TSoftClassPtr<AMA_RoomRewardActor> RewardClass, const FMA_RewardItemInfo& RewardInfo, AMA_CharacterBase* Character)
{
	if (RewardClass.IsNull())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[RewardToken][Run] NotifyRewardCollected Reward=%s Character=%s"),
		*RewardClass.ToSoftObjectPath().ToString(),
		*GetNameSafe(Character));

	RunState.CollectedRewardClasses.Add(RewardClass);
	if (RewardInfo.Rarity != EMA_RewardRarity::Origin)
	{
		RunState.CollectedRewardInfos.Add(RewardInfo);
	}
	AccumulateSetTokensFromReward(RewardClass, Character);
	if (!RewardInfo.bCanDuplicate)
	{
		RunState.UnavailableRewardClasses.AddUnique(RewardClass);
	}
	OnRewardCollected.Broadcast(RewardInfo);
}

void UMA_RunSubsystem::NotifyRewardCollectedWithSetTokens(
	TSoftClassPtr<AMA_RoomRewardActor> RewardClass,
	const FMA_RewardItemInfo& RewardInfo,
	const TMap<FGameplayTag, int32>& SetTokens,
	AMA_CharacterBase* Character)
{
	if (RewardClass.IsNull())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[RewardToken][Run] NotifyRewardCollectedWithSetTokens Reward=%s Character=%s"),
		*RewardClass.ToSoftObjectPath().ToString(),
		*GetNameSafe(Character));

	RunState.CollectedRewardClasses.Add(RewardClass);
	if (RewardInfo.Rarity != EMA_RewardRarity::Origin)
	{
		RunState.CollectedRewardInfos.Add(RewardInfo);
	}
	AccumulateSetTokens(SetTokens, RewardClass.ToSoftObjectPath().ToString(), Character);
	if (!RewardInfo.bCanDuplicate)
	{
		RunState.UnavailableRewardClasses.AddUnique(RewardClass);
	}
	OnRewardCollected.Broadcast(RewardInfo);
}

void UMA_RunSubsystem::AccumulateSetTokensFromReward(TSoftClassPtr<AMA_RoomRewardActor> RewardClass, AMA_CharacterBase* Character)
{
	if (RewardClass.IsNull())
	{
		return;
	}

	UClass* RewardActorClass = RewardClass.LoadSynchronous();
	if (!RewardActorClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardToken][Run] Reward class load failed: %s"),
			*RewardClass.ToSoftObjectPath().ToString());
		return;
	}

	const AMA_RoomRewardActor* RewardCDO = RewardActorClass->GetDefaultObject<AMA_RoomRewardActor>();
	if (!RewardCDO)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardToken][Run] Reward CDO missing: %s"),
			*RewardActorClass->GetName());
		return;
	}

	AccumulateSetTokens(RewardCDO->GetSetTokens(), RewardActorClass->GetName(), Character);
}

void UMA_RunSubsystem::AccumulateSetTokens(
	const TMap<FGameplayTag, int32>& SetTokens,
	const FString& RewardDebugName,
	AMA_CharacterBase* Character)
{
	UE_LOG(LogTemp, Log, TEXT("[RewardToken][Run] Accumulate tokens from %s TokenEntries=%d"),
		*RewardDebugName,
		SetTokens.Num());

	for (const TPair<FGameplayTag, int32>& TokenPair : SetTokens)
	{
		const FGameplayTag& TokenTag = TokenPair.Key;
		const int32 AddedCount = TokenPair.Value;
		if (!TokenTag.IsValid() || AddedCount == 0)
		{
			continue;
		}

		const int32 OldCount = RunState.CollectedRewardTokenCounts.FindRef(TokenTag);
		const int32 NewCount = OldCount + AddedCount;

		UE_LOG(LogTemp, Log, TEXT("[RewardToken][Run] Token=%s Added=%d Old=%d New=%d"),
			*TokenTag.ToString(),
			AddedCount,
			OldCount,
			NewCount);

		if (NewCount == 0)
		{
			RunState.CollectedRewardTokenCounts.Remove(TokenTag);
		}
		else
		{
			RunState.CollectedRewardTokenCounts.Add(TokenTag, NewCount);
		}

		ApplyUnlockedSetEffectTiers(TokenTag, OldCount, NewCount, Character);
	}
}

void UMA_RunSubsystem::ApplyUnlockedSetEffectTiers(FGameplayTag TokenTag, int32 OldCount, int32 NewCount, AMA_CharacterBase* Character)
{
	if (!TokenTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] Invalid token tag. Old=%d New=%d"), OldCount, NewCount);
		return;
	}

	const FGameplayTag SetTokenRoot = FGameplayTag::RequestGameplayTag(TEXT("Set.Token"));
	if (!TokenTag.MatchesTag(SetTokenRoot))
	{
		return;
	}

	if (NewCount <= OldCount)
	{
		UE_LOG(LogTemp, Log, TEXT("[SetEffect] Token count did not increase. Token=%s Old=%d New=%d"),
			*TokenTag.ToString(),
			OldCount,
			NewCount);
		return;
	}

	if (!IsValid(SetEffectData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] SetEffectData is missing. Token=%s Old=%d New=%d"),
			*TokenTag.ToString(),
			OldCount,
			NewCount);
		return;
	}

	if (!IsValid(Character))
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] Token %s reached %d, but Character is missing."), *TokenTag.ToString(), NewCount);
		return;
	}

	AMA_PlayerStateBase* PlayerState = Character->GetMAPlayerState();
	if (!PlayerState)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] PlayerState missing. Token=%s Character=%s"),
			*TokenTag.ToString(),
			*GetNameSafe(Character));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[SetEffect] Check tiers. Token=%s Old=%d New=%d Definitions=%d"),
		*TokenTag.ToString(),
		OldCount,
		NewCount,
		SetEffectData->SetEffects.Num());

	bool bFoundDefinition = false;
	for (const FMA_SetEffectDefinition& Definition : SetEffectData->SetEffects)
	{
		if (Definition.SetTokenTag != TokenTag)
		{
			continue;
		}

		bFoundDefinition = true;
		UE_LOG(LogTemp, Log, TEXT("[SetEffect] Matched definition. Token=%s Tiers=%d"),
			*TokenTag.ToString(),
			Definition.Tiers.Num());

		for (const FMA_SetEffectTier& Tier : Definition.Tiers)
		{
			if (Tier.RequiredCount <= 0 || !Tier.GrantedPayloadToken.IsValid() || Tier.GrantedPayloadCount <= 0)
			{
				UE_LOG(LogTemp, Warning, TEXT("[SetEffect] Invalid tier skipped. Token=%s Required=%d Payload=%s PayloadCount=%d"),
					*TokenTag.ToString(),
					Tier.RequiredCount,
					*Tier.GrantedPayloadToken.ToString(),
					Tier.GrantedPayloadCount);
				continue;
			}

			UE_LOG(LogTemp, Log, TEXT("[SetEffect] Tier check. Token=%s Required=%d Payload=%s PayloadCount=%d Reached=%s"),
				*TokenTag.ToString(),
				Tier.RequiredCount,
				*Tier.GrantedPayloadToken.ToString(),
				Tier.GrantedPayloadCount,
				(OldCount < Tier.RequiredCount && NewCount >= Tier.RequiredCount) ? TEXT("true") : TEXT("false"));

			if (OldCount < Tier.RequiredCount && NewCount >= Tier.RequiredCount)
			{
				if (ApplySetEffectTierPayload(Tier.GrantedPayloadToken, Tier.GrantedPayloadCount, Character))
				{
					PlaySetEffectTierFeedback(TokenTag, Tier, Character);
				}
			}
		}
	}

	if (!bFoundDefinition)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] No definition matched token: %s"),
			*TokenTag.ToString());
	}
}

bool UMA_RunSubsystem::ApplySetEffectTierPayload(FGameplayTag PayloadTokenTag, int32 PayloadCount, AMA_CharacterBase* Character)
{
	if (!PayloadTokenTag.IsValid() || PayloadCount <= 0 || !IsValid(Character))
	{
		return false;
	}

	const int32 OldPayloadCount = RunState.CollectedRewardTokenCounts.FindRef(PayloadTokenTag);
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardTokenPayloadDataAsset* TokenData = Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;
	if (!TokenData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] RewardTokenPayloadData is missing. Payload=%s Old=%d New=%d"),
			*PayloadTokenTag.ToString(),
			OldPayloadCount,
			OldPayloadCount + PayloadCount);
		return false;
	}

	const FMA_RewardTokenPayload* Payload = TokenData->TokenPayloads.Find(PayloadTokenTag);
	if (!Payload)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SetEffect] Payload token not found: %s Old=%d New=%d"),
			*PayloadTokenTag.ToString(),
			OldPayloadCount,
			OldPayloadCount + PayloadCount);
		return false;
	}

	const int32 NewPayloadCount = OldPayloadCount + PayloadCount;
	RunState.CollectedRewardTokenCounts.Add(PayloadTokenTag, NewPayloadCount);

	UE_LOG(LogTemp, Log, TEXT("[SetEffect] Applying payload. Payload=%s Count=%d Old=%d New=%d Character=%s"),
		*PayloadTokenTag.ToString(),
		PayloadCount,
		OldPayloadCount,
		NewPayloadCount,
		*GetNameSafe(Character));

	MARewardGrantUtils::ApplyRewardPayloadToCharacter(Character, *Payload, PayloadCount);
	return true;
}

void UMA_RunSubsystem::PlaySetEffectTierFeedback(FGameplayTag SetTokenTag, const FMA_SetEffectTier& Tier, AMA_CharacterBase* Character)
{
	if (!IsValid(Character))
	{
		return;
	}

	FLinearColor ElementColor = FLinearColor::White;
	bool bHasElementColor = false;
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		if (const UMA_ElementVisualData* ElementData = Settings->ElementVisualData.LoadSynchronous())
		{
			bHasElementColor = ElementData->TryGetColorForSetToken(SetTokenTag, ElementColor);
		}
	}

	if (!Tier.ActivationMessage.IsEmpty())
	{
		Character->ShowPlayerMessage(Tier.ActivationMessage, bHasElementColor ? ElementColor : Tier.ActivationMessageColor);
	}

	if (!Tier.BoostOverlayWidgetClass || !Tier.GrantedPayloadToken.IsValid())
	{
		return;
	}

	AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Character->GetController());
	if (!PC)
	{
		PC = Cast<AMA_PlayerControllerBase>(Character->GetWorld() ? Character->GetWorld()->GetFirstPlayerController() : nullptr);
	}

	if (!PC)
	{
		return;
	}

	UMA_PlayerHUD* HUD = PC->GetPlayerHUD();
	if (!HUD)
	{
		return;
	}

	const FName OverlayKey = Tier.GrantedPayloadToken.GetTagName();
	HUD->PlayBoostOverlay(
		OverlayKey,
		Tier.BoostOverlayWidgetClass,
		bHasElementColor ? ElementColor : Tier.BoostOverlayColor,
		Tier.BoostOverlayIntensity,
		/*bRefresh=*/false);

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return;
	}

	TWeakObjectPtr<UMA_PlayerHUD> WeakHUD = HUD;
	FTimerHandle StopOverlayTimerHandle;
	World->GetTimerManager().SetTimer(
		StopOverlayTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [WeakHUD, OverlayKey]()
		{
			if (UMA_PlayerHUD* ExistingHUD = WeakHUD.Get())
			{
				ExistingHUD->StopBoostOverlay(OverlayKey);
			}
		}),
		FMath::Max(Tier.BoostOverlayDuration, 0.05f),
		/*bLoop=*/false);
}

void UMA_RunSubsystem::SetSelectedCharacter(UMA_CharacterSelectionData* CharacterData)
{
	SetSelectedCharacterInternal(CharacterData, /*bEffectsApplied=*/true);
}

void UMA_RunSubsystem::ApplySelectedCharacterToPlayer(AMA_CharacterBase* Player)
{
	if (!IsValid(Player) || !IsValid(SelectedCharacterData) || bSelectedCharacterEffectsApplied)
	{
		return;
	}

	if (SelectedCharacterData->SkeletalMesh)
	{
		Player->ApplyMesh(SelectedCharacterData->SkeletalMesh, SelectedCharacterData->AnimClass);
	}

	Player->OverrideSFXSet(SelectedCharacterData->SFXSet);

	AMA_PlayerStateBase* PlayerState = Player->GetMAPlayerState();
	if (PlayerState)
	{
		PlayerState->AddPersistentTags(SelectedCharacterData->PersistentTags);
		PlayerState->AddStatModifier(SelectedCharacterData->StatModifier);

		if (SelectedCharacterData->bRefillHealthOnSelect)
		{
			Player->Heal(PlayerState->GetFinalStats().MaxHealth);
		}
	}

	SelectedCharacterData->ApplyActiveSkillLoadoutToPlayer(Player);

	SetSelectedCharacterInternal(SelectedCharacterData, /*bEffectsApplied=*/true);
}

void UMA_RunSubsystem::SetSelectedCharacterInternal(UMA_CharacterSelectionData* CharacterData, bool bEffectsApplied)
{
	SelectedCharacterData = CharacterData;
	bSelectedCharacterEffectsApplied = IsValid(CharacterData) && bEffectsApplied;

	if (!IsValid(CharacterData))
	{
		RunState.OriginType = EMA_OriginType::None;
		RunState.OriginTag = FGameplayTag();
		RunState.OriginRewardInfo = FMA_RewardItemInfo();
		OnOriginChanged.Broadcast(RunState.OriginType, RunState.OriginRewardInfo);
		return;
	}

	RunState.OriginType = CharacterData->OriginType;
	RunState.OriginTag = CharacterData->OriginTag;
	RunState.OriginRewardInfo = CharacterData->DisplayInfo;
	OnOriginChanged.Broadcast(RunState.OriginType, RunState.OriginRewardInfo);
}

void UMA_RunSubsystem::ClearSelectedCharacter()
{
	SetSelectedCharacterInternal(nullptr, /*bEffectsApplied=*/false);
}

bool UMA_RunSubsystem::IsRewardAlreadyCollected(TSoftClassPtr<AMA_RoomRewardActor> RewardClass) const
{
	if (RewardClass.IsNull())
	{
		return false;
	}

	const FSoftObjectPath QueryPath = RewardClass.ToSoftObjectPath();
	for (const TSoftClassPtr<AMA_RoomRewardActor>& Collected : RunState.CollectedRewardClasses)
	{
		if (Collected.ToSoftObjectPath() == QueryPath)
		{
			return true;
		}
	}
	return false;
}

bool UMA_RunSubsystem::IsRewardUnavailable(TSoftClassPtr<AMA_RoomRewardActor> RewardClass) const
{
	if (RewardClass.IsNull())
	{
		return false;
	}

	const FSoftObjectPath QueryPath = RewardClass.ToSoftObjectPath();
	for (const TSoftClassPtr<AMA_RoomRewardActor>& Unavailable : RunState.UnavailableRewardClasses)
	{
		if (Unavailable.ToSoftObjectPath() == QueryPath)
		{
			return true;
		}
	}
	return false;
}

// ─────────────────────────────────────────────────────────────
//  Run Map
// ─────────────────────────────────────────────────────────────

bool UMA_RunSubsystem::TrySelectMapNode(int32 NodeID, FGeneratedRoomResult& OutResult)
{
	OutResult = FGeneratedRoomResult();

	if (!CanSelectMapNode(NodeID))
	{
		return false;
	}

	FMA_RunMapNode* Node = FindMutableMapNode(NodeID);
	if (!Node || Node->RoomID.IsNone())
	{
		return false;
	}

	FRoomDefinition Room;
	if (!FindRoomDefinitionByID(Node->RoomID, Room))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] TrySelectMapNode: RoomID '%s'를 RoomPoolData에서 찾을 수 없습니다."),
			*Node->RoomID.ToString());
		return false;
	}

	for (FMA_RunMapNode& MapNode : RunMapData.Nodes)
	{
		MapNode.bReachable = false;
	}

	Node->bVisited = true;
	RunMapData.CurrentNodeID = NodeID;

	OutResult.Room = Room;
	OutResult.NodeID = NodeID;
	OutResult.AbsoluteDepth = Node->AbsoluteDepth;
	OutResult.RegionIndex = RunMapData.RegionIndex;
	return true;
}

bool UMA_RunSubsystem::TryAutoSelectRegionStartMapNode(FGeneratedRoomResult& OutResult)
{
	OutResult = FGeneratedRoomResult();

	if (!IsValid(RunMapGenerationData) || RunMapData.CurrentNodeID != INDEX_NONE)
	{
		return false;
	}

	const ERoomType RegionStartRoomType = RunMapData.RegionIndex == 0
		? RunMapGenerationData->FirstRegionStartRoomType
		: RunMapGenerationData->SubsequentRegionStartRoomType;

	const FMA_RunMapNode* CandidateNode = nullptr;
	int32 SelectableNodeCount = 0;

	for (const FMA_RunMapNode& Node : RunMapData.Nodes)
	{
		if (!CanSelectMapNode(Node.NodeID))
		{
			continue;
		}

		++SelectableNodeCount;
		CandidateNode = &Node;
	}

	if (SelectableNodeCount != 1 || !CandidateNode || CandidateNode->RoomType != RegionStartRoomType)
	{
		return false;
	}

	return TrySelectMapNode(CandidateNode->NodeID, OutResult);
}

bool UMA_RunSubsystem::CanSelectMapNode(int32 NodeID) const
{
	const FMA_RunMapNode* Node = FindMapNode(NodeID);
	if (!Node || Node->bVisited || !Node->bReachable)
	{
		return false;
	}

	if (RunMapData.CurrentNodeID == INDEX_NONE)
	{
		return Node->FloorIndex == 0;
	}

	const FMA_RunMapNode* CurrentNode = FindMapNode(RunMapData.CurrentNodeID);
	return CurrentNode && CurrentNode->bCleared && CurrentNode->ConnectedNodeIDs.Contains(NodeID);
}

void UMA_RunSubsystem::MarkCurrentMapNodeCleared()
{
	FMA_RunMapNode* CurrentNode = FindMutableMapNode(RunMapData.CurrentNodeID);
	if (!CurrentNode)
	{
		FRoomDefinition CurrentRoom;
		if (FindRoomDefinitionByID(RunState.CurrentRoomID, CurrentRoom)
			&& IsValid(RoomExitOfferGenerationData)
			&& CurrentRoom.RoomType == RoomExitOfferGenerationData->BossRoomType)
		{
			AdvanceToNextDirectRegion();
		}
		return;
	}

	CurrentNode->bVisited = true;
	CurrentNode->bCleared = true;

	const bool bClearedBossNode = CurrentNode->NodeID == RunMapData.BossNodeID
		|| CurrentNode->FloorIndex >= (IsValid(RunMapGenerationData) ? RunMapGenerationData->TotalFloors - 1 : MAX_int32);
	const int32 NextRegionStartDepth = CurrentNode->AbsoluteDepth + 1;
	const int32 NextRegionIndex = RunMapData.RegionIndex + 1;

	if (bClearedBossNode)
	{
		GenerateRegionMap(NextRegionIndex, NextRegionStartDepth);
		return;
	}

	RefreshReachableMapNodes();
}

void UMA_RunSubsystem::RefreshReachableMapNodes()
{
	for (FMA_RunMapNode& Node : RunMapData.Nodes)
	{
		Node.bReachable = false;
	}

	if (RunMapData.CurrentNodeID == INDEX_NONE)
	{
		for (FMA_RunMapNode& Node : RunMapData.Nodes)
		{
			if (Node.FloorIndex == 0 && !Node.bVisited)
			{
				Node.bReachable = true;
			}
		}
		return;
	}

	const FMA_RunMapNode* CurrentNode = FindMapNode(RunMapData.CurrentNodeID);
	if (!CurrentNode || !CurrentNode->bCleared)
	{
		return;
	}

	for (int32 NextNodeID : CurrentNode->ConnectedNodeIDs)
	{
		if (FMA_RunMapNode* NextNode = FindMutableMapNode(NextNodeID))
		{
			NextNode->bReachable = !NextNode->bVisited;
		}
	}
}

bool UMA_RunSubsystem::GetMapNodeByID(int32 NodeID, FMA_RunMapNode& OutNode) const
{
	if (const FMA_RunMapNode* Node = FindMapNode(NodeID))
	{
		OutNode = *Node;
		return true;
	}
	return false;
}

bool UMA_RunSubsystem::GenerateNextRoomExitOffers(int32 OfferCount, TArray<FMA_RoomExitOffer>& OutOffers)
{
	OutOffers.Reset();

	if (!IsValid(RoomPoolData) || !IsValid(RoomExitOfferGenerationData))
	{
		return false;
	}

	const int32 TargetOfferCount = FMath::Clamp(
		OfferCount > 0 ? OfferCount : RoomExitOfferGenerationData->ExitOfferCount,
		1,
		3);

	const int32 NextDepth = RunState.CurrentDepth + 1;
	const int32 RegionIndex = RunState.CurrentRegionIndex;
	UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Generate start: CurrentDepth=%d NextDepth=%d Region=%d Target=%d CurrentLevel=%s RewardThemeTokenCount=%d RuleCount=%d"),
		RunState.CurrentDepth,
		NextDepth,
		RegionIndex,
		TargetOfferCount,
		*RunState.CurrentStreamingLevelName.ToString(),
		RoomExitOfferGenerationData->RewardThemeTokens.Num(),
		RoomExitOfferGenerationData->RoomTypeRules.Num());

	if (ShouldForceRegionStartOffer(NextDepth))
	{
		const ERoomType StartRoomType = RoomExitOfferGenerationData->GetRegionStartRoomType(RegionIndex);
		FRoomDefinition StartRoom;
		if (PickRoomDefinitionForDirectOffer(StartRoomType, NextDepth, StartRoom, /*bAllowZeroWeightFallback=*/true))
		{
			FMA_RoomExitOffer StartOffer;
			StartOffer.RoomType = StartRoomType;
			StartOffer.GeneratedRoom.Room = StartRoom;
			StartOffer.GeneratedRoom.AbsoluteDepth = NextDepth;
			StartOffer.GeneratedRoom.RegionIndex = RegionIndex;
			OutOffers.Add(StartOffer);
			RecordExitOffers(OutOffers);
			return true;
		}

		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] GenerateNextRoomExitOffers: 지역 시작 방 타입 '%s' 후보가 없어 일반 후보 생성을 시도합니다."),
			*UEnum::GetValueAsString(StartRoomType));
	}

	if (ShouldForceBossOffer(NextDepth))
	{
		FRoomDefinition BossRoom;
		const ERoomType BossRoomType = RoomExitOfferGenerationData->BossRoomType;
		if (PickRoomDefinitionForDirectOffer(BossRoomType, NextDepth, BossRoom, /*bAllowZeroWeightFallback=*/true))
		{
			FMA_RoomExitOffer BossOffer;
			BossOffer.RoomType = BossRoomType;
			BossOffer.GeneratedRoom.Room = BossRoom;
			BossOffer.GeneratedRoom.AbsoluteDepth = NextDepth;
			BossOffer.GeneratedRoom.RegionIndex = RegionIndex;
			OutOffers.Add(BossOffer);
			RecordExitOffers(OutOffers);
			return true;
		}

		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] GenerateNextRoomExitOffers: Boss Depth %d에 보스 방 후보가 없어 일반 후보 생성을 시도합니다."), NextDepth);
	}

	TSet<FString> UsedOfferKeys;
	const int32 MaxAttempts = FMath::Max(RoomExitOfferGenerationData->MaxGenerationAttempts, TargetOfferCount);

	for (int32 Attempt = 0; Attempt < MaxAttempts && OutOffers.Num() < TargetOfferCount; ++Attempt)
	{
		TArray<const FMA_RoomExitOfferTypeRule*> EligibleRules;
		TArray<const FMA_RoomExitOfferTypeRule*> RequiredRules;
		float TotalWeight = 0.f;

		for (const FMA_RoomExitOfferTypeRule& Rule : RoomExitOfferGenerationData->RoomTypeRules)
		{
			if (Rule.RoomType == ERoomType::Error || Rule.Weight < 0.f)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=InvalidOrNegativeWeight Weight=%.2f"),
					*UEnum::GetValueAsString(Rule.RoomType),
					Rule.Weight);
				continue;
			}

			if (!Rule.FixedOfferDepths.IsEmpty() && !Rule.FixedOfferDepths.Contains(NextDepth))
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=FixedDepthMismatch NextDepth=%d"),
					*UEnum::GetValueAsString(Rule.RoomType),
					NextDepth);
				continue;
			}

			const int32 RunOffered = RunState.RunOfferedRoomTypeCounts.FindRef(Rule.RoomType);
			const int32 RegionOffered = RunState.RegionOfferedRoomTypeCounts.FindRef(Rule.RoomType);
			const int32 BatchOffered = OutOffers.FilterByPredicate([RoomType = Rule.RoomType](const FMA_RoomExitOffer& Offer)
			{
				return Offer.RoomType == RoomType;
			}).Num();
			const bool bCanHaveMultipleTokenVariants = Rule.bUseRewardThemeToken
				&& !RoomExitOfferGenerationData->RewardThemeTokens.IsEmpty();

			if (!bCanHaveMultipleTokenVariants && BatchOffered > 0)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=AlreadyOfferedInBatchWithoutTokenVariant Batch=%d"),
					*UEnum::GetValueAsString(Rule.RoomType),
					BatchOffered);
				continue;
			}

			if (Rule.MaxOffersPerRun > 0 && RunOffered + BatchOffered >= Rule.MaxOffersPerRun)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=MaxRun RunOffered=%d Batch=%d Max=%d"),
					*UEnum::GetValueAsString(Rule.RoomType),
					RunOffered,
					BatchOffered,
					Rule.MaxOffersPerRun);
				continue;
			}

			if (Rule.MaxOffersPerRegion > 0 && RegionOffered + BatchOffered >= Rule.MaxOffersPerRegion)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=MaxRegion RegionOffered=%d Batch=%d Max=%d"),
					*UEnum::GetValueAsString(Rule.RoomType),
					RegionOffered,
					BatchOffered,
					Rule.MaxOffersPerRegion);
				continue;
			}

			if (!HasRoomDefinitionForDirectOffer(Rule.RoomType, NextDepth))
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip rule: RoomType=%s Reason=NoRoomDefinitionForDirectOffer NextDepth=%d CurrentLevel=%s"),
					*UEnum::GetValueAsString(Rule.RoomType),
					NextDepth,
					*RunState.CurrentStreamingLevelName.ToString());
				continue;
			}

			EligibleRules.Add(&Rule);

			const bool bNeedsRunMinimum = Rule.MinOffersPerRun > 0 && RunOffered + BatchOffered < Rule.MinOffersPerRun;
			const bool bNeedsRegionMinimum = Rule.MinOffersPerRegion > 0 && RegionOffered + BatchOffered < Rule.MinOffersPerRegion;
			const bool bFixedOfferDue = !Rule.FixedOfferDepths.IsEmpty()
				&& Rule.FixedOfferDepths.Contains(NextDepth)
				&& BatchOffered <= 0;
			if (bFixedOfferDue || bNeedsRunMinimum || bNeedsRegionMinimum)
			{
				RequiredRules.Add(&Rule);
			}
			else if (Rule.Weight > 0.f)
			{
				TotalWeight += Rule.Weight;
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Attempt=%d CurrentOffers=%d Eligible=%d Required=%d TotalWeight=%.2f"),
			Attempt,
			OutOffers.Num(),
			EligibleRules.Num(),
			RequiredRules.Num(),
			TotalWeight);

		const FMA_RoomExitOfferTypeRule* PickedRule = nullptr;
		if (!RequiredRules.IsEmpty())
		{
			PickedRule = RequiredRules[RandomStream.RandRange(0, RequiredRules.Num() - 1)];
		}
		else if (TotalWeight > 0.f)
		{
			float Roll = RandomStream.FRandRange(0.f, TotalWeight);
			for (const FMA_RoomExitOfferTypeRule* Rule : EligibleRules)
			{
				if (!Rule || Rule->Weight <= 0.f)
				{
					continue;
				}

				Roll -= Rule->Weight;
				if (Roll <= 0.f)
				{
					PickedRule = Rule;
					break;
				}
			}
		}

		if (!PickedRule)
		{
			UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Stop generation: no picked rule. Offers=%d Target=%d"),
				OutOffers.Num(),
				TargetOfferCount);
			break;
		}

		FGameplayTag RewardThemeToken;
		if (PickedRule->bUseRewardThemeToken && !RoomExitOfferGenerationData->RewardThemeTokens.IsEmpty())
		{
			RewardThemeToken = RoomExitOfferGenerationData->RewardThemeTokens[
				RandomStream.RandRange(0, RoomExitOfferGenerationData->RewardThemeTokens.Num() - 1)];
		}

		UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Picked rule: RoomType=%s Token=%s"),
			*UEnum::GetValueAsString(PickedRule->RoomType),
			RewardThemeToken.IsValid() ? *RewardThemeToken.ToString() : TEXT("None"));

		const FString OfferKey = FString::Printf(
			TEXT("%s|%s"),
			*UEnum::GetValueAsString(PickedRule->RoomType),
			RewardThemeToken.IsValid() ? *RewardThemeToken.ToString() : TEXT("None"));
		if (UsedOfferKeys.Contains(OfferKey))
		{
			UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip picked offer: duplicate key %s"),
				*OfferKey);
			continue;
		}

		FRoomDefinition Room;
		if (!PickRoomDefinitionForDirectOffer(PickedRule->RoomType, NextDepth, Room))
		{
			UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Skip picked offer: PickRoomDefinitionForDirectOffer failed RoomType=%s NextDepth=%d"),
				*UEnum::GetValueAsString(PickedRule->RoomType),
				NextDepth);
			continue;
		}

		FMA_RoomExitOffer Offer;
		Offer.RoomType = PickedRule->RoomType;
		Offer.RewardThemeToken = RewardThemeToken;
		Offer.GeneratedRoom.Room = Room;
		Offer.GeneratedRoom.AbsoluteDepth = NextDepth;
		Offer.GeneratedRoom.RegionIndex = RegionIndex;
		Offer.GeneratedRoom.RewardThemeToken = RewardThemeToken;

		UsedOfferKeys.Add(OfferKey);
		OutOffers.Add(Offer);
		UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Added offer: Index=%d RoomType=%s RoomID=%s Level=%s Token=%s"),
			OutOffers.Num() - 1,
			*UEnum::GetValueAsString(Offer.RoomType),
			*Room.RoomID.ToString(),
			*Room.GetLevelName().ToString(),
			RewardThemeToken.IsValid() ? *RewardThemeToken.ToString() : TEXT("None"));
	}

	if (OutOffers.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Generate failed: no offers."));
		return false;
	}

	UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] Generate finished: Offers=%d Target=%d"),
		OutOffers.Num(),
		TargetOfferCount);
	RecordExitOffers(OutOffers);
	return true;
}

bool UMA_RunSubsystem::GenerateRegionMap(int32 RegionIndex, int32 RegionStartDepth)
{
	if (!IsValid(RunMapGenerator))
	{
		RunMapGenerator = NewObject<UMA_RunMapGenerator>(this);
	}

	if (!IsValid(RunMapGenerator) || !IsValid(RunMapGenerationData) || !IsValid(RoomPoolData))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] GenerateRegionMap: RunMapGenerator/RunMapGenerationData/RoomPoolData 중 NULL이 있습니다."));
		return false;
	}

	TSet<FName> UsedUniqueRoomIDs;
	for (const FName& RoomID : RunState.VisitedRoomIDs)
	{
		UsedUniqueRoomIDs.Add(RoomID);
	}

	FMA_RunMapData NewMap;
	if (!RunMapGenerator->GenerateMap(
		RunMapGenerationData,
		RoomPoolData,
		RunState.Seed,
		/*ActIndex=*/0,
		RegionIndex,
		RegionStartDepth,
		UsedUniqueRoomIDs,
		RunState.CurrentStreamingLevelName,
		NewMap))
	{
		return false;
	}

	RunMapData = NewMap;
	RunState.CurrentRegionIndex = RegionIndex;
	RunState.RegionOfferedRoomTypeCounts.Reset();
	RunState.RegionEnteredRoomTypeCounts.Reset();
	RefreshReachableMapNodes();
	return true;
}

bool UMA_RunSubsystem::FindRoomDefinitionByID(FName RoomID, FRoomDefinition& OutRoom) const
{
	if (!IsValid(RoomPoolData) || RoomID.IsNone())
	{
		return false;
	}

	for (const FRoomDefinition& Room : RoomPoolData->Rooms)
	{
		if (Room.RoomID == RoomID)
		{
			OutRoom = Room;
			return true;
		}
	}

	return false;
}

bool UMA_RunSubsystem::PickRoomDefinitionForDirectOffer(ERoomType RoomType, int32 Depth, FRoomDefinition& OutRoom, bool bAllowZeroWeightFallback)
{
	if (!IsValid(RoomPoolData))
	{
		return false;
	}

	const ERunPhase Phase = ResolvePhaseFromDepth(Depth);
	TArray<const FRoomDefinition*> Candidates;
	TArray<const FRoomDefinition*> ZeroWeightFallbackCandidates;
	float TotalWeight = 0.f;

	for (const FRoomDefinition& Room : RoomPoolData->Rooms)
	{
		if (Room.RoomType != RoomType || Room.GetLevelName().IsNone())
		{
			continue;
		}

		if (Depth < Room.MinDepth || Depth > Room.MaxDepth)
		{
			continue;
		}

		if (!Room.AllowedPhase.IsEmpty() && !Room.AllowedPhase.Contains(Phase))
		{
			continue;
		}

		if (Room.bUnique && RunState.VisitedRoomIDs.Contains(Room.RoomID))
		{
			continue;
		}

		if (Room.GetLevelName() == RunState.CurrentStreamingLevelName)
		{
			continue;
		}

		if (Room.Weight <= 0.f)
		{
			if (bAllowZeroWeightFallback)
			{
				ZeroWeightFallbackCandidates.Add(&Room);
			}
			continue;
		}

		Candidates.Add(&Room);
		TotalWeight += Room.Weight;
	}

	if (Candidates.IsEmpty() || TotalWeight <= 0.f)
	{
		if (bAllowZeroWeightFallback && !ZeroWeightFallbackCandidates.IsEmpty())
		{
			OutRoom = *ZeroWeightFallbackCandidates[RandomStream.RandRange(0, ZeroWeightFallbackCandidates.Num() - 1)];
			return true;
		}
		return false;
	}

	float Roll = RandomStream.FRandRange(0.f, TotalWeight);
	for (const FRoomDefinition* Candidate : Candidates)
	{
		if (!Candidate)
		{
			continue;
		}

		Roll -= Candidate->Weight;
		if (Roll <= 0.f)
		{
			OutRoom = *Candidate;
			return true;
		}
	}

	OutRoom = *Candidates.Last();
	return true;
}

bool UMA_RunSubsystem::HasRoomDefinitionForDirectOffer(ERoomType RoomType, int32 Depth) const
{
	if (!IsValid(RoomPoolData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] RoomPool unavailable for RoomType=%s Depth=%d"),
			*UEnum::GetValueAsString(RoomType),
			Depth);
		return false;
	}

	const ERunPhase Phase = ResolvePhaseFromDepth(Depth);
	int32 MatchedRoomType = 0;
	int32 RejectedNoLevel = 0;
	int32 RejectedDepth = 0;
	int32 RejectedPhase = 0;
	int32 RejectedUnique = 0;
	int32 RejectedSameLevel = 0;
	int32 RejectedZeroWeight = 0;
	for (const FRoomDefinition& Room : RoomPoolData->Rooms)
	{
		if (Room.RoomType != RoomType)
		{
			continue;
		}

		++MatchedRoomType;
		if (Room.GetLevelName().IsNone())
		{
			++RejectedNoLevel;
			continue;
		}

		if (Depth < Room.MinDepth || Depth > Room.MaxDepth)
		{
			++RejectedDepth;
			continue;
		}

		if (!Room.AllowedPhase.IsEmpty() && !Room.AllowedPhase.Contains(Phase))
		{
			++RejectedPhase;
			continue;
		}

		if (Room.bUnique && RunState.VisitedRoomIDs.Contains(Room.RoomID))
		{
			++RejectedUnique;
			continue;
		}

		if (Room.GetLevelName() == RunState.CurrentStreamingLevelName)
		{
			++RejectedSameLevel;
			continue;
		}

		if (Room.Weight <= 0.f)
		{
			++RejectedZeroWeight;
			continue;
		}

		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("[ExitOfferDebug] NoRoomDefinition detail: RoomType=%s Depth=%d Phase=%s CurrentLevel=%s MatchedType=%d NoLevel=%d DepthRejected=%d PhaseRejected=%d UniqueRejected=%d SameLevelRejected=%d ZeroWeightRejected=%d"),
		*UEnum::GetValueAsString(RoomType),
		Depth,
		*UEnum::GetValueAsString(Phase),
		*RunState.CurrentStreamingLevelName.ToString(),
		MatchedRoomType,
		RejectedNoLevel,
		RejectedDepth,
		RejectedPhase,
		RejectedUnique,
		RejectedSameLevel,
		RejectedZeroWeight);
	return false;
}

FMA_RunMapNode* UMA_RunSubsystem::FindMutableMapNode(int32 NodeID)
{
	return RunMapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}

const FMA_RunMapNode* UMA_RunSubsystem::FindMapNode(int32 NodeID) const
{
	return RunMapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}

void UMA_RunSubsystem::CommitEnteredRoom(const FRoomDefinition& InRoom)
{
	if (const FMA_RunMapNode* CurrentNode = FindMapNode(RunMapData.CurrentNodeID))
	{
		RunState.CurrentDepth = CurrentNode->AbsoluteDepth;
		RunState.CurrentPhase = ResolvePhaseFromDepth(RunState.CurrentDepth);
	}

	RunState.CurrentRoomID = InRoom.RoomID;
	RunState.CurrentStreamingLevelName = InRoom.GetLevelName();
	RunState.CurrentRewardThemeToken = FGameplayTag();
	RunState.VisitedRoomIDs.AddUnique(InRoom.RoomID);
	RunState.RunEnteredRoomTypeCounts.FindOrAdd(InRoom.RoomType)++;
	RunState.RegionEnteredRoomTypeCounts.FindOrAdd(InRoom.RoomType)++;

	OnRoomEntered.Broadcast(RunState);
}

void UMA_RunSubsystem::CommitEnteredRoom(const FGeneratedRoomResult& GeneratedRoom)
{
	if (GeneratedRoom.AbsoluteDepth != INDEX_NONE)
	{
		RunState.CurrentDepth = GeneratedRoom.AbsoluteDepth;
		RunState.CurrentPhase = ResolvePhaseFromDepth(RunState.CurrentDepth);
		RunState.CurrentRegionIndex = GeneratedRoom.RegionIndex;
		if (GeneratedRoom.NodeID == INDEX_NONE)
		{
			RunMapData.CurrentNodeID = INDEX_NONE;
		}
	}
	else if (const FMA_RunMapNode* CurrentNode = FindMapNode(RunMapData.CurrentNodeID))
	{
		RunState.CurrentDepth = CurrentNode->AbsoluteDepth;
		RunState.CurrentPhase = ResolvePhaseFromDepth(RunState.CurrentDepth);
	}

	RunState.CurrentRoomID = GeneratedRoom.Room.RoomID;
	RunState.CurrentStreamingLevelName = GeneratedRoom.Room.GetLevelName();
	RunState.CurrentRewardThemeToken = GeneratedRoom.RewardThemeToken;
	RunState.VisitedRoomIDs.AddUnique(GeneratedRoom.Room.RoomID);
	RunState.RunEnteredRoomTypeCounts.FindOrAdd(GeneratedRoom.Room.RoomType)++;
	RunState.RegionEnteredRoomTypeCounts.FindOrAdd(GeneratedRoom.Room.RoomType)++;

	OnRoomEntered.Broadcast(RunState);
}

bool UMA_RunSubsystem::HasVisitedRoom(FName RoomID) const
{
	return RunState.VisitedRoomIDs.Contains(RoomID);
}

// ─────────────────────────────────────────────────────────────
//  Phase Resolution
// ─────────────────────────────────────────────────────────────

ERunPhase UMA_RunSubsystem::ResolvePhaseFromDepth(int32 Depth) const
{
	if (Depth <= 9)  return ERunPhase::First;
	if (Depth <= 19) return ERunPhase::Second;
	if (Depth <= 29) return ERunPhase::Third;
	return ERunPhase::Fourth;
}

// ─────────────────────────────────────────────────────────────
//  Initialization
// ─────────────────────────────────────────────────────────────

bool UMA_RunSubsystem::LoadRoomPoolData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] LoadRoomPoolData: RunSystemSettings를 로드할 수 없습니다. Project Settings에서 설정을 확인하세요."));
		return false;
	}

	if (Settings->RoomPoolData.IsNull())
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] LoadRoomPoolData: RunSystemSettings에 RoomPoolData가 설정되지 않았습니다. 룸 생성이 불가능합니다."));
		return false;
	}

	RoomPoolData = Settings->RoomPoolData.LoadSynchronous();
	if (!IsValid(RoomPoolData))
	{
		UE_LOG(LogTemp, Error, TEXT("[RunSubsystem] LoadRoomPoolData: RoomPoolData 로드 실패. 에셋 경로를 확인하세요."));
		return false;
	}

	return true;
}

bool UMA_RunSubsystem::LoadRunMapGenerationData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadRunMapGenerationData: RunSystemSettings를 로드할 수 없습니다. 노드 맵 fallback은 비활성화됩니다."));
		return false;
	}

	if (Settings->RunMapGenerationData.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadRunMapGenerationData: RunMapGenerationData가 설정되지 않았습니다. Hades식 직접 진행에는 필요하지 않으며, 노드 맵 fallback만 비활성화됩니다."));
		return false;
	}

	RunMapGenerationData = Settings->RunMapGenerationData.LoadSynchronous();
	if (!IsValid(RunMapGenerationData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadRunMapGenerationData: RunMapGenerationData 로드 실패. 노드 맵 fallback은 비활성화됩니다."));
		return false;
	}

	return true;
}

bool UMA_RunSubsystem::LoadRoomExitOfferGenerationData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->RoomExitOfferGenerationData.IsNull())
	{
		RoomExitOfferGenerationData = NewObject<UMA_RoomExitOfferGenerationData>(this);
		return IsValid(RoomExitOfferGenerationData);
	}

	RoomExitOfferGenerationData = Settings->RoomExitOfferGenerationData.LoadSynchronous();
	if (!IsValid(RoomExitOfferGenerationData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadRoomExitOfferGenerationData: RoomExitOfferGenerationData 로드 실패. C++ 기본 설정을 사용합니다."));
		RoomExitOfferGenerationData = NewObject<UMA_RoomExitOfferGenerationData>(this);
		return IsValid(RoomExitOfferGenerationData);
	}

	return true;
}

bool UMA_RunSubsystem::LoadRunCurseData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->RunCurseData.IsNull())
	{
		RunCurseData = nullptr;
		return false;
	}

	RunCurseData = Settings->RunCurseData.LoadSynchronous();
	if (!IsValid(RunCurseData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadRunCurseData: RunCurseData 로드 실패. 저주 강화 판정은 비활성화됩니다."));
		return false;
	}

	return true;
}

bool UMA_RunSubsystem::LoadExperienceLevelData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->ExperienceLevelData.IsNull())
	{
		ExperienceLevelData = nullptr;
		return false;
	}

	ExperienceLevelData = Settings->ExperienceLevelData.LoadSynchronous();
	if (!IsValid(ExperienceLevelData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadExperienceLevelData: ExperienceLevelData 로드 실패. 경험치 레벨업은 비활성화됩니다."));
		return false;
	}

	return true;
}

bool UMA_RunSubsystem::LoadLevelUpStatData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->LevelUpStatData.IsNull())
	{
		LevelUpStatData = nullptr;
		return false;
	}

	LevelUpStatData = Settings->LevelUpStatData.LoadSynchronous();
	if (!IsValid(LevelUpStatData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadLevelUpStatData: LevelUpStatData 로드 실패. 레벨업 스탯 투자는 비활성화됩니다."));
		return false;
	}

	return true;
}

int32 UMA_RunSubsystem::GetGemRewardAmountForDepth(int32 /*Depth*/) const
{
	return IsValid(RoomExitOfferGenerationData)
		? FMath::Max(0, RoomExitOfferGenerationData->GemRewardAmount)
		: 0;
}

void UMA_RunSubsystem::RecordExitOffers(const TArray<FMA_RoomExitOffer>& Offers)
{
	for (const FMA_RoomExitOffer& Offer : Offers)
	{
		if (Offer.RoomType == ERoomType::Error)
		{
			continue;
		}

		RunState.RunOfferedRoomTypeCounts.FindOrAdd(Offer.RoomType)++;
		RunState.RegionOfferedRoomTypeCounts.FindOrAdd(Offer.RoomType)++;
	}
}

bool UMA_RunSubsystem::ShouldForceBossOffer(int32 NextDepth) const
{
	return IsValid(RoomExitOfferGenerationData) && NextDepth >= GetCurrentRegionBossDepth();
}

bool UMA_RunSubsystem::ShouldForceRegionStartOffer(int32 NextDepth) const
{
	return IsValid(RoomExitOfferGenerationData)
		&& RunState.CurrentRegionIndex > 0
		&& NextDepth == RunState.CurrentRegionStartDepth;
}

int32 UMA_RunSubsystem::GetCurrentRegionBossDepth() const
{
	return IsValid(RoomExitOfferGenerationData)
		? RoomExitOfferGenerationData->GetBossAbsoluteDepth(RunState.CurrentRegionStartDepth)
		: MAX_int32;
}

void UMA_RunSubsystem::AdvanceToNextDirectRegion()
{
	RunState.CurrentRegionIndex++;
	RunState.CurrentRegionStartDepth = RunState.CurrentDepth + 1;
	RunState.RegionOfferedRoomTypeCounts.Reset();
	RunState.RegionEnteredRoomTypeCounts.Reset();
	RunMapData = FMA_RunMapData();
}

bool UMA_RunSubsystem::LoadSetEffectData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings) || Settings->SetEffectData.IsNull())
	{
		SetEffectData = nullptr;
		return false;
	}

	SetEffectData = Settings->SetEffectData.LoadSynchronous();
	if (!IsValid(SetEffectData))
	{
		UE_LOG(LogTemp, Warning, TEXT("[RunSubsystem] LoadSetEffectData: SetEffectData 로드 실패. 세트 효과는 비활성화됩니다."));
		return false;
	}

	return true;
}
