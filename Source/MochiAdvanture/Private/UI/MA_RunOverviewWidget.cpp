#include "UI/MA_RunOverviewWidget.h"

#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/WrapBox.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"
#include "Room/MA_RoomRewardActor.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_AutoImageButtonWidget.h"
#include "UI/MA_RunMapWidget.h"
#include "UI/MA_RunRewardDetailsWidget.h"

namespace
{
	FText MakeRunOverviewFloatText(float Value)
	{
		FNumberFormattingOptions NumberFormat;
		NumberFormat.SetMinimumFractionalDigits(1);
		NumberFormat.SetMaximumFractionalDigits(1);
		return FText::AsNumber(
			Value,
			&NumberFormat);
	}

	FText MakeRunOverviewMultiplierText(float Value)
	{
		FNumberFormattingOptions NumberFormat;
		NumberFormat.SetMinimumFractionalDigits(2);
		NumberFormat.SetMaximumFractionalDigits(2);
		return FText::AsNumber(
			Value,
			&NumberFormat);
	}

	void SetRunOverviewFloatText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(MakeRunOverviewFloatText(Value));
		}
	}

	void SetRunOverviewMultiplierText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(MakeRunOverviewMultiplierText(Value));
		}
	}

	void SetRunOverviewRoundedText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(FText::AsNumber(FMath::RoundToInt(Value)));
		}
	}

	void SetRunOverviewIntText(UTextBlock* TextBlock, int32 Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(FText::AsNumber(Value));
		}
	}

	FString GetRunOverviewTokenFallbackDisplayName(const FGameplayTag& TokenTag)
	{
		const FString TagString = TokenTag.ToString();
		FString Left;
		FString Right;
		if (TagString.Split(TEXT("."), &Left, &Right, ESearchCase::CaseSensitive, ESearchDir::FromEnd))
		{
			return Right;
		}

		return TagString;
	}

	FText MakeRunOverviewSignedCountText(int32 Count)
	{
		return FText::FromString(FString::Printf(TEXT("%+d"), Count));
	}

	const FName RunOverviewSetTokenNames[] =
	{
		TEXT("Set.Token.Flame"),
		TEXT("Set.Token.Lightning"),
		TEXT("Set.Token.Wind"),
		TEXT("Set.Token.Ice"),
		TEXT("Set.Token.Light"),
		TEXT("Set.Token.Dark"),
		TEXT("Set.Token.Earth"),
		TEXT("Set.Token.Blood")
	};

	bool IsRunOverviewSetTierToken(const FGameplayTag& TokenTag)
	{
		static const FGameplayTag SetTierRoot = FGameplayTag::RequestGameplayTag(TEXT("Set.Tier"), false);
		return TokenTag.IsValid() && SetTierRoot.IsValid() && TokenTag.MatchesTag(SetTierRoot);
	}

	void ApplyRunOverviewPayloadDisplayData(
		FMA_RunOverviewTokenEntry& Entry,
		const FMA_RewardTokenPayload* Payload)
	{
		if (!Payload)
		{
			return;
		}

		if (!Payload->DisplayName.IsEmpty())
		{
			Entry.DisplayName = Payload->DisplayName;
		}

		if (!Payload->Description.IsEmpty())
		{
			Entry.Description = Payload->Description;
		}

		Entry.Icon = Payload->Icon;
		Entry.DisplayPriority = Payload->DisplayPriority;
	}
}

void UMA_RunOverviewWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UMA_RunOverviewWidget::HandleCloseButtonClicked);
		CloseButton->OnClicked.AddDynamic(this, &UMA_RunOverviewWidget::HandleCloseButtonClicked);
	}
	if (SetTabButton)
	{
		SetTabButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_RunOverviewWidget::HandleSetTabButtonClicked);
		SetTabButton->OnAutoButtonClicked.AddDynamic(this, &UMA_RunOverviewWidget::HandleSetTabButtonClicked);
	}
	if (StatsTabButton)
	{
		StatsTabButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_RunOverviewWidget::HandleStatsTabButtonClicked);
		StatsTabButton->OnAutoButtonClicked.AddDynamic(this, &UMA_RunOverviewWidget::HandleStatsTabButtonClicked);
	}
	if (ItemsTabButton)
	{
		ItemsTabButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_RunOverviewWidget::HandleItemsTabButtonClicked);
		ItemsTabButton->OnAutoButtonClicked.AddDynamic(this, &UMA_RunOverviewWidget::HandleItemsTabButtonClicked);
	}
	if (MapTabButton)
	{
		MapTabButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_RunOverviewWidget::HandleMapTabButtonClicked);
		MapTabButton->OnAutoButtonClicked.AddDynamic(this, &UMA_RunOverviewWidget::HandleMapTabButtonClicked);
	}
	if (UMA_RunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		RunSubsystem->OnLevelUpStatsChanged.RemoveDynamic(this, &UMA_RunOverviewWidget::RefreshRunOverview);
		RunSubsystem->OnLevelUpStatsChanged.AddDynamic(this, &UMA_RunOverviewWidget::RefreshRunOverview);
	}

	RefreshRunOverview();
}

void UMA_RunOverviewWidget::RefreshRunOverview()
{
	CacheCollectedTokenEntries();
	CacheSetOverviewEntries();
	CacheCollectedItemEntries();
	RefreshSummaryTexts();
	RefreshStatTexts();
	RefreshLevelUpStatPointText();
	RebuildLevelUpStatEntryList();
	RebuildSetTokenButtonList();
	RebuildSetEffectButtonList();
	RebuildItemButtonList();
	RefreshTabVisibility();

	if (CachedSetEffectEntries.IsValidIndex(0))
	{
		SelectSetEffectByIndex(0);
	}
	else if (CachedSetTokenEntries.IsValidIndex(0))
	{
		SelectSetTokenByIndex(0);
	}
	else
	{
		if (RewardDetailsWidget)
		{
			RewardDetailsWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (EmptyRewardText)
		{
			EmptyRewardText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	if (CachedItemEntries.IsValidIndex(0))
	{
		SelectItemByIndex(0);
	}
	else if (ItemDetailsWidget)
	{
		ItemDetailsWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::SelectRewardByIndex(int32 RewardIndex)
{
	SelectTokenByIndex(RewardIndex);
}

void UMA_RunOverviewWidget::SelectTokenByIndex(int32 TokenIndex)
{
	if (!CachedTokenEntries.IsValidIndex(TokenIndex) || !RewardDetailsWidget)
	{
		return;
	}

	RewardDetailsWidget->SetRewardInfo(MakeRewardInfoFromTokenEntry(CachedTokenEntries[TokenIndex]));
	RewardDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::SelectSetTokenByIndex(int32 TokenIndex)
{
	if (!CachedSetTokenEntries.IsValidIndex(TokenIndex) || !RewardDetailsWidget)
	{
		return;
	}

	RewardDetailsWidget->SetRewardInfo(MakeRewardInfoFromTokenEntry(CachedSetTokenEntries[TokenIndex]));
	RewardDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (EmptySetEffectText)
	{
		EmptySetEffectText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::SelectSetEffectByIndex(int32 SetEffectIndex)
{
	if (!CachedSetEffectEntries.IsValidIndex(SetEffectIndex) || !RewardDetailsWidget)
	{
		return;
	}

	RewardDetailsWidget->SetRewardInfo(MakeRewardInfoFromTokenEntry(CachedSetEffectEntries[SetEffectIndex]));
	RewardDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (EmptySetEffectText)
	{
		EmptySetEffectText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::SelectItemByIndex(int32 ItemIndex)
{
	if (!CachedItemEntries.IsValidIndex(ItemIndex) || !ItemDetailsWidget)
	{
		return;
	}

	ItemDetailsWidget->SetRewardInfo(CachedItemEntries[ItemIndex].RewardInfo);
	ItemDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyItemText)
	{
		EmptyItemText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::SelectOverviewTab(EMA_RunOverviewTab NewTab)
{
	ActiveTab = NewTab;
	RefreshTabVisibility();

	if (ActiveTab == EMA_RunOverviewTab::Map)
	{
		RefreshMapPreview();
	}
}

void UMA_RunOverviewWidget::CloseRunOverview()
{
	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(GetOwningPlayer()))
	{
		PC->CloseRunOverviewWidget();
		return;
	}

	RemoveFromParent();
}

bool UMA_RunOverviewWidget::UpgradeLevelUpStat(FGameplayTag StatTag)
{
	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem || !RunSubsystem->TryUpgradeLevelUpStat(StatTag))
	{
		return false;
	}

	RefreshRunOverview();
	return true;
}

void UMA_RunOverviewWidget::CacheCollectedTokenEntries()
{
	CachedTokenEntries.Reset();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();
	CachedTokenEntries.Reserve(RunState.CollectedRewardTokenCounts.Num());
	TMap<FGameplayTag, int32> TokenEntryIndexes;
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardTokenPayloadDataAsset* TokenData = Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;

	for (const TPair<FGameplayTag, int32>& TokenPair : RunState.CollectedRewardTokenCounts)
	{
		const FGameplayTag& TokenTag = TokenPair.Key;
		const int32 Count = TokenPair.Value;
		if (!TokenTag.IsValid() || Count == 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		if (Payload && !Payload->bShowInRunOverview)
		{
			continue;
		}

		int32 EntryIndex = INDEX_NONE;
		if (const int32* ExistingIndex = TokenEntryIndexes.Find(TokenTag))
		{
			EntryIndex = *ExistingIndex;
		}
		else
		{
			EntryIndex = CachedTokenEntries.AddDefaulted();
			TokenEntryIndexes.Add(TokenTag, EntryIndex);

			FMA_RunOverviewTokenEntry& NewEntry = CachedTokenEntries[EntryIndex];
			NewEntry.TokenTag = TokenTag;
			NewEntry.DisplayName = FText::FromString(GetRunOverviewTokenFallbackDisplayName(TokenTag));
		}

		FMA_RunOverviewTokenEntry& Entry = CachedTokenEntries[EntryIndex];
		Entry.TotalCount += Count;

		if (Payload)
		{
			if (!Payload->DisplayName.IsEmpty())
			{
				Entry.DisplayName = Payload->DisplayName;
			}

			if (!Payload->Description.IsEmpty())
			{
				Entry.Description = Payload->Description;
			}

			Entry.Icon = Payload->Icon;
			Entry.DisplayPriority = Payload->DisplayPriority;
		}
	}

	CachedTokenEntries.RemoveAll([](const FMA_RunOverviewTokenEntry& Entry)
	{
		return Entry.TotalCount == 0;
	});

	CachedTokenEntries.Sort([](const FMA_RunOverviewTokenEntry& A, const FMA_RunOverviewTokenEntry& B)
	{
		if (A.DisplayPriority != B.DisplayPriority)
		{
			return A.DisplayPriority < B.DisplayPriority;
		}

		const FString AName = A.DisplayName.ToString();
		const FString BName = B.DisplayName.ToString();
		if (AName != BName)
		{
			return AName < BName;
		}

		return A.TokenTag.ToString() < B.TokenTag.ToString();
	});
}

void UMA_RunOverviewWidget::CacheSetOverviewEntries()
{
	CachedSetTokenEntries.Reset();
	CachedSetEffectEntries.Reset();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardTokenPayloadDataAsset* TokenData = Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;

	CachedSetTokenEntries.Reserve(UE_ARRAY_COUNT(RunOverviewSetTokenNames));
	for (const FName& TokenName : RunOverviewSetTokenNames)
	{
		const FGameplayTag TokenTag = FGameplayTag::RequestGameplayTag(TokenName, false);
		if (!TokenTag.IsValid())
		{
			continue;
		}

		FMA_RunOverviewTokenEntry Entry;
		Entry.TokenTag = TokenTag;
		Entry.TotalCount = RunState.CollectedRewardTokenCounts.FindRef(TokenTag);
		Entry.DisplayName = FText::FromString(GetRunOverviewTokenFallbackDisplayName(TokenTag));

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		ApplyRunOverviewPayloadDisplayData(Entry, Payload);
		CachedSetTokenEntries.Add(Entry);
	}

	for (const TPair<FGameplayTag, int32>& TokenPair : RunState.CollectedRewardTokenCounts)
	{
		const FGameplayTag& TokenTag = TokenPair.Key;
		const int32 Count = TokenPair.Value;
		if (!IsRunOverviewSetTierToken(TokenTag) || Count == 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		if (Payload && !Payload->bShowInRunOverview)
		{
			continue;
		}

		FMA_RunOverviewTokenEntry Entry;
		Entry.TokenTag = TokenTag;
		Entry.TotalCount = Count;
		Entry.DisplayName = FText::FromString(GetRunOverviewTokenFallbackDisplayName(TokenTag));
		ApplyRunOverviewPayloadDisplayData(Entry, Payload);
		CachedSetEffectEntries.Add(Entry);
	}

	CachedSetEffectEntries.Sort([](const FMA_RunOverviewTokenEntry& A, const FMA_RunOverviewTokenEntry& B)
	{
		if (A.DisplayPriority != B.DisplayPriority)
		{
			return A.DisplayPriority < B.DisplayPriority;
		}

		const FString AName = A.DisplayName.ToString();
		const FString BName = B.DisplayName.ToString();
		if (AName != BName)
		{
			return AName < BName;
		}

		return A.TokenTag.ToString() < B.TokenTag.ToString();
	});
}

void UMA_RunOverviewWidget::CacheCollectedItemEntries()
{
	CachedItemEntries.Reset();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();
	CachedItemEntries.Reserve(RunState.CollectedRewardInfos.Num());
	for (int32 Index = 0; Index < RunState.CollectedRewardInfos.Num(); ++Index)
	{
		FMA_RunOverviewItemEntry& Entry = CachedItemEntries.AddDefaulted_GetRef();
		Entry.RewardInfo = RunState.CollectedRewardInfos[Index];
		Entry.CollectedIndex = Index;
	}
}

void UMA_RunOverviewWidget::RefreshSummaryTexts() const
{
	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();

	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(RunState.TotalSouls));
	}

	if (DepthText)
	{
		DepthText->SetText(FText::AsNumber(RunState.CurrentDepth));
	}

	if (RoomsClearedText)
	{
		RoomsClearedText->SetText(FText::AsNumber(RunState.RoomsCleared));
	}

	if (RewardCountText)
	{
		RewardCountText->SetText(FText::AsNumber(CachedTokenEntries.Num()));
	}
}

void UMA_RunOverviewWidget::RefreshLevelUpStatPointText() const
{
	if (!LevelUpStatPointText)
	{
		return;
	}

	const UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	LevelUpStatPointText->SetText(FText::AsNumber(RunSubsystem ? RunSubsystem->GetUnspentStatPoints() : 0));
}

void UMA_RunOverviewWidget::RebuildLevelUpStatEntryList()
{
	if (!LevelUpStatBox)
	{
		return;
	}

	LevelUpStatBox->ClearChildren();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	const UMA_LevelUpStatDataAsset* LevelUpStatData = RunSubsystem ? RunSubsystem->GetLevelUpStatData() : nullptr;
	if (!LevelUpStatData || !LevelUpStatEntryWidgetClass)
	{
		return;
	}

	for (const FMA_LevelUpStatEntry& Entry : LevelUpStatData->GetSortedEntries())
	{
		if (!Entry.StatTag.IsValid())
		{
			continue;
		}

		UMA_LevelUpStatEntryWidget* EntryWidget = CreateWidget<UMA_LevelUpStatEntryWidget>(
			GetOwningPlayer(),
			LevelUpStatEntryWidgetClass);
		if (!EntryWidget)
		{
			continue;
		}

		EntryWidget->InitializeLevelUpStatEntry(this, Entry);
		LevelUpStatBox->AddChild(EntryWidget);
	}
}

void UMA_RunOverviewWidget::RefreshStatTexts() const
{
	const AMA_PlayerStateBase* PlayerState = GetOwningMAPlayerState();
	if (!PlayerState)
	{
		return;
	}

	const FMAPlayerStatSet& PreClampStats = PlayerState->GetPreClampStats();
	const FMAStatScaleMultiplierSet Multipliers = PlayerState->GetStatScaleMultipliers();
	const FMAStatScaleMultiplierSet FinalMultipliers = PlayerState->GetFinalStatScaleMultipliers();
	const FMAPlayerStatSet& FinalStats = PlayerState->GetFinalStats();

	SetRunOverviewRoundedText(MaxHealthPreClampText, PreClampStats.MaxHealth);
	SetRunOverviewMultiplierText(MaxHealthMultiplierText, Multipliers.MaxHealth);
	SetRunOverviewMultiplierText(MaxHealthFinalMultiplierText, FinalMultipliers.MaxHealth);
	SetRunOverviewRoundedText(MaxHealthFinalText, FinalStats.MaxHealth);

	SetRunOverviewFloatText(DamagePreClampText, PreClampStats.Damage);
	SetRunOverviewMultiplierText(DamageMultiplierText, Multipliers.Damage);
	SetRunOverviewMultiplierText(DamageFinalMultiplierText, FinalMultipliers.Damage);
	SetRunOverviewFloatText(DamageFinalText, FinalStats.Damage);

	SetRunOverviewFloatText(AttackSpeedPreClampText, PreClampStats.AttackSpeed);
	SetRunOverviewMultiplierText(AttackSpeedMultiplierText, Multipliers.AttackSpeed);
	SetRunOverviewMultiplierText(AttackSpeedFinalMultiplierText, FinalMultipliers.AttackSpeed);
	SetRunOverviewFloatText(AttackSpeedFinalText, FinalStats.AttackSpeed);

	SetRunOverviewFloatText(DodgeCooldownPreClampText, PreClampStats.SkillCooldown);
	SetRunOverviewMultiplierText(DodgeCooldownMultiplierText, Multipliers.SkillCooldown);
	SetRunOverviewMultiplierText(DodgeCooldownFinalMultiplierText, FinalMultipliers.SkillCooldown);
	SetRunOverviewFloatText(DodgeCooldownFinalText, FinalStats.SkillCooldown);
	SetRunOverviewFloatText(SkillCooldownPreClampText, PreClampStats.SkillCooldown);
	SetRunOverviewMultiplierText(SkillCooldownMultiplierText, Multipliers.SkillCooldown);
	SetRunOverviewMultiplierText(SkillCooldownFinalMultiplierText, FinalMultipliers.SkillCooldown);
	SetRunOverviewFloatText(SkillCooldownFinalText, FinalStats.SkillCooldown);

	SetRunOverviewRoundedText(ProjectileSpeedPreClampText, PreClampStats.ProjectileSpeed);
	SetRunOverviewMultiplierText(ProjectileSpeedMultiplierText, Multipliers.ProjectileSpeed);
	SetRunOverviewMultiplierText(ProjectileSpeedFinalMultiplierText, FinalMultipliers.ProjectileSpeed);
	SetRunOverviewRoundedText(ProjectileSpeedFinalText, FinalStats.ProjectileSpeed);

	SetRunOverviewRoundedText(RangePreClampText, PreClampStats.Range);
	SetRunOverviewMultiplierText(RangeMultiplierText, Multipliers.Range);
	SetRunOverviewMultiplierText(RangeFinalMultiplierText, FinalMultipliers.Range);
	SetRunOverviewRoundedText(RangeFinalText, FinalStats.Range);

	SetRunOverviewIntText(ProjectileCountPreClampText, PreClampStats.ProjectileCount);
	SetRunOverviewMultiplierText(ProjectileCountMultiplierText, Multipliers.ProjectileCount);
	SetRunOverviewMultiplierText(ProjectileCountFinalMultiplierText, FinalMultipliers.ProjectileCount);
	SetRunOverviewIntText(ProjectileCountFinalText, FinalStats.ProjectileCount);

	SetRunOverviewFloatText(SpreadAnglePreClampText, PreClampStats.SpreadAngle);
	SetRunOverviewMultiplierText(SpreadAngleMultiplierText, Multipliers.SpreadAngle);
	SetRunOverviewMultiplierText(SpreadAngleFinalMultiplierText, FinalMultipliers.SpreadAngle);
	SetRunOverviewFloatText(SpreadAngleFinalText, FinalStats.SpreadAngle);

	SetRunOverviewRoundedText(MaxSpeedPreClampText, PreClampStats.MaxSpeed);
	SetRunOverviewMultiplierText(MaxSpeedMultiplierText, Multipliers.MaxSpeed);
	SetRunOverviewMultiplierText(MaxSpeedFinalMultiplierText, FinalMultipliers.MaxSpeed);
	SetRunOverviewRoundedText(MaxSpeedFinalText, FinalStats.MaxSpeed);

	SetRunOverviewFloatText(ProjectileScalePreClampText, PreClampStats.ProjectileScale);
	SetRunOverviewMultiplierText(ProjectileScaleMultiplierText, Multipliers.ProjectileScale);
	SetRunOverviewMultiplierText(ProjectileScaleFinalMultiplierText, FinalMultipliers.ProjectileScale);
	SetRunOverviewFloatText(ProjectileScaleFinalText, FinalStats.ProjectileScale);

	SetRunOverviewIntText(PiercePreClampText, PreClampStats.Pierce);
	SetRunOverviewMultiplierText(PierceMultiplierText, Multipliers.Pierce);
	SetRunOverviewMultiplierText(PierceFinalMultiplierText, FinalMultipliers.Pierce);
	SetRunOverviewIntText(PierceFinalText, FinalStats.Pierce);
}

void UMA_RunOverviewWidget::RefreshMapPreview()
{
	if (!MapWidget)
	{
		return;
	}

	MapWidget->SetReadOnly(true);
	MapWidget->RefreshRunMap();
}

void UMA_RunOverviewWidget::RefreshTabVisibility()
{
	if (SetTabPanel)
	{
		SetTabPanel->SetVisibility(ActiveTab == EMA_RunOverviewTab::Set ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (StatsTabPanel)
	{
		StatsTabPanel->SetVisibility(ActiveTab == EMA_RunOverviewTab::Stats ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ItemsTabPanel)
	{
		ItemsTabPanel->SetVisibility(ActiveTab == EMA_RunOverviewTab::Items ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (MapTabPanel)
	{
		MapTabPanel->SetVisibility(ActiveTab == EMA_RunOverviewTab::Map ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::RebuildTokenButtonList()
{
	if (!RewardIconBox)
	{
		return;
	}

	RewardIconBox->ClearChildren();

	for (int32 Index = 0; Index < CachedTokenEntries.Num(); ++Index)
	{
		AddTokenButton(CachedTokenEntries[Index], Index);
	}
}

void UMA_RunOverviewWidget::RebuildSetTokenButtonList()
{
	if (!SetTokenBox)
	{
		return;
	}

	SetTokenBox->ClearChildren();
	for (int32 Index = 0; Index < CachedSetTokenEntries.Num(); ++Index)
	{
		AddSetTokenButton(CachedSetTokenEntries[Index], Index);
	}
}

void UMA_RunOverviewWidget::RebuildSetEffectButtonList()
{
	UWrapBox* TargetBox = SetEffectBox ? SetEffectBox.Get() : RewardIconBox.Get();
	if (!TargetBox)
	{
		return;
	}

	TargetBox->ClearChildren();
	for (int32 Index = 0; Index < CachedSetEffectEntries.Num(); ++Index)
	{
		AddSetEffectButton(CachedSetEffectEntries[Index], Index);
	}

	const bool bHasEffects = CachedSetEffectEntries.Num() > 0;
	if (EmptySetEffectText)
	{
		EmptySetEffectText->SetVisibility(bHasEffects ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(bHasEffects ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void UMA_RunOverviewWidget::RebuildItemButtonList()
{
	if (!ItemBox)
	{
		return;
	}

	ItemBox->ClearChildren();
	for (int32 Index = 0; Index < CachedItemEntries.Num(); ++Index)
	{
		AddItemButton(CachedItemEntries[Index], Index);
	}

	if (EmptyItemText)
	{
		EmptyItemText->SetVisibility(CachedItemEntries.IsEmpty() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewWidget::AddTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex)
{
	if (!RewardIconBox)
	{
		return;
	}

	UMA_RunRewardIconButton* IconButton = NewObject<UMA_RunRewardIconButton>(this);
	if (!IconButton)
	{
		return;
	}

	IconButton->InitializeTokenButton(this, TokenIndex);

	USizeBox* SizeBox = NewObject<USizeBox>(IconButton);
	SizeBox->SetWidthOverride(TokenButtonSize.X);
	SizeBox->SetHeightOverride(TokenButtonSize.Y);

	UTextBlock* TokenText = NewObject<UTextBlock>(SizeBox);
	TokenText->SetText(FText::Format(
		FText::FromString(TEXT("{0} ({1})")),
		TokenEntry.DisplayName,
		MakeRunOverviewSignedCountText(TokenEntry.TotalCount)));
	TokenText->SetVisibility(ESlateVisibility::HitTestInvisible);

	SizeBox->AddChild(TokenText);
	IconButton->AddChild(SizeBox);
	RewardIconBox->AddChild(IconButton);
}

void UMA_RunOverviewWidget::AddSetTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex)
{
	if (!SetTokenBox)
	{
		return;
	}

	UMA_RunRewardIconButton* IconButton = NewObject<UMA_RunRewardIconButton>(this);
	if (!IconButton)
	{
		return;
	}

	IconButton->InitializeSetTokenButton(this, TokenIndex);

	USizeBox* SizeBox = NewObject<USizeBox>(IconButton);
	SizeBox->SetWidthOverride(TokenButtonSize.X);
	SizeBox->SetHeightOverride(TokenButtonSize.Y);

	if (UTexture2D* LoadedIcon = TokenEntry.Icon.LoadSynchronous())
	{
		UHorizontalBox* TokenContent = NewObject<UHorizontalBox>(SizeBox);

		USizeBox* IconSizeBox = NewObject<USizeBox>(TokenContent);
		IconSizeBox->SetWidthOverride(32.f);
		IconSizeBox->SetHeightOverride(32.f);

		UImage* TokenIconImage = NewObject<UImage>(IconSizeBox);
		TokenIconImage->SetBrushFromTexture(LoadedIcon, true);
		TokenIconImage->SetVisibility(ESlateVisibility::HitTestInvisible);

		IconSizeBox->AddChild(TokenIconImage);
		TokenContent->AddChild(IconSizeBox);

		UTextBlock* CountText = NewObject<UTextBlock>(TokenContent);
		CountText->SetText(MakeRunOverviewSignedCountText(TokenEntry.TotalCount));
		CountText->SetVisibility(ESlateVisibility::HitTestInvisible);
		TokenContent->AddChild(CountText);

		SizeBox->AddChild(TokenContent);
	}
	else
	{
		UTextBlock* TokenText = NewObject<UTextBlock>(SizeBox);
		TokenText->SetText(FText::Format(
			FText::FromString(TEXT("{0} ({1})")),
			TokenEntry.DisplayName,
			MakeRunOverviewSignedCountText(TokenEntry.TotalCount)));
		TokenText->SetVisibility(ESlateVisibility::HitTestInvisible);

		SizeBox->AddChild(TokenText);
	}
	IconButton->AddChild(SizeBox);
	SetTokenBox->AddChild(IconButton);
}

void UMA_RunOverviewWidget::AddSetEffectButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 SetEffectIndex)
{
	UWrapBox* TargetBox = SetEffectBox ? SetEffectBox.Get() : RewardIconBox.Get();
	if (!TargetBox)
	{
		return;
	}

	UMA_RunRewardIconButton* IconButton = NewObject<UMA_RunRewardIconButton>(this);
	if (!IconButton)
	{
		return;
	}

	IconButton->InitializeSetEffectButton(this, SetEffectIndex);

	USizeBox* SizeBox = NewObject<USizeBox>(IconButton);
	SizeBox->SetWidthOverride(TokenButtonSize.X);
	SizeBox->SetHeightOverride(TokenButtonSize.Y);

	UTextBlock* TokenText = NewObject<UTextBlock>(SizeBox);
	TokenText->SetText(FText::Format(
		FText::FromString(TEXT("{0} ({1})")),
		TokenEntry.DisplayName,
		MakeRunOverviewSignedCountText(TokenEntry.TotalCount)));
	TokenText->SetVisibility(ESlateVisibility::HitTestInvisible);

	SizeBox->AddChild(TokenText);
	IconButton->AddChild(SizeBox);
	TargetBox->AddChild(IconButton);
}

void UMA_RunOverviewWidget::AddItemButton(const FMA_RunOverviewItemEntry& ItemEntry, int32 ItemIndex)
{
	if (!ItemBox)
	{
		return;
	}

	UMA_RunRewardIconButton* IconButton = NewObject<UMA_RunRewardIconButton>(this);
	if (!IconButton)
	{
		return;
	}

	IconButton->InitializeItemButton(this, ItemIndex);

	USizeBox* SizeBox = NewObject<USizeBox>(IconButton);
	SizeBox->SetWidthOverride(TokenButtonSize.X);
	SizeBox->SetHeightOverride(TokenButtonSize.Y);

	UTextBlock* ItemText = NewObject<UTextBlock>(SizeBox);
	ItemText->SetText(ItemEntry.RewardInfo.ItemName.IsEmpty()
		? FText::Format(FText::FromString(TEXT("Item {0}")), FText::AsNumber(ItemEntry.CollectedIndex + 1))
		: ItemEntry.RewardInfo.ItemName);
	ItemText->SetVisibility(ESlateVisibility::HitTestInvisible);

	SizeBox->AddChild(ItemText);
	IconButton->AddChild(SizeBox);
	ItemBox->AddChild(IconButton);
}

FMA_RewardItemInfo UMA_RunOverviewWidget::MakeRewardInfoFromTokenEntry(const FMA_RunOverviewTokenEntry& TokenEntry) const
{
	FMA_RewardItemInfo Info;
	Info.ItemName = FText::Format(
		FText::FromString(TEXT("{0} ({1})")),
		TokenEntry.DisplayName,
		MakeRunOverviewSignedCountText(TokenEntry.TotalCount));
	Info.Description = TokenEntry.Description;
	Info.Icon = TokenEntry.Icon;
	Info.Rarity = EMA_RewardRarity::None;
	return Info;
}

UMA_RunSubsystem* UMA_RunOverviewWidget::GetRunSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UMA_RunSubsystem>();
	}

	return nullptr;
}

AMA_PlayerStateBase* UMA_RunOverviewWidget::GetOwningMAPlayerState() const
{
	const APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return nullptr;
	}

	return PC->GetPlayerState<AMA_PlayerStateBase>();
}

void UMA_RunOverviewWidget::HandleCloseButtonClicked()
{
	CloseRunOverview();
}

void UMA_RunOverviewWidget::HandleSetTabButtonClicked()
{
	SelectOverviewTab(EMA_RunOverviewTab::Set);
}

void UMA_RunOverviewWidget::HandleStatsTabButtonClicked()
{
	SelectOverviewTab(EMA_RunOverviewTab::Stats);
}

void UMA_RunOverviewWidget::HandleItemsTabButtonClicked()
{
	SelectOverviewTab(EMA_RunOverviewTab::Items);
}

void UMA_RunOverviewWidget::HandleMapTabButtonClicked()
{
	SelectOverviewTab(EMA_RunOverviewTab::Map);
}

void UMA_RunRewardIconButton::InitializeRewardButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InRewardIndex)
{
	InitializeTokenButton(InOwnerWidget, InRewardIndex);
}

void UMA_RunRewardIconButton::InitializeTokenButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InTokenIndex)
{
	OwnerWidget = InOwnerWidget;
	EntryType = EMA_RunOverviewButtonEntryType::Token;
	EntryIndex = InTokenIndex;
	InitIsFocusable(false);

	OnClicked.RemoveDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
	OnClicked.AddDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
}

void UMA_RunRewardIconButton::InitializeSetTokenButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InTokenIndex)
{
	OwnerWidget = InOwnerWidget;
	EntryType = EMA_RunOverviewButtonEntryType::SetToken;
	EntryIndex = InTokenIndex;
	InitIsFocusable(false);

	OnClicked.RemoveDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
	OnClicked.AddDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
}

void UMA_RunRewardIconButton::InitializeSetEffectButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InSetEffectIndex)
{
	OwnerWidget = InOwnerWidget;
	EntryType = EMA_RunOverviewButtonEntryType::SetEffect;
	EntryIndex = InSetEffectIndex;
	InitIsFocusable(false);

	OnClicked.RemoveDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
	OnClicked.AddDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
}

void UMA_RunRewardIconButton::InitializeItemButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InItemIndex)
{
	OwnerWidget = InOwnerWidget;
	EntryType = EMA_RunOverviewButtonEntryType::Item;
	EntryIndex = InItemIndex;
	InitIsFocusable(false);

	OnClicked.RemoveDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
	OnClicked.AddDynamic(this, &UMA_RunRewardIconButton::HandleClicked);
}

void UMA_RunRewardIconButton::HandleClicked()
{
	if (!OwnerWidget)
	{
		return;
	}

	switch (EntryType)
	{
	case EMA_RunOverviewButtonEntryType::SetToken:
		OwnerWidget->SelectSetTokenByIndex(EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::SetEffect:
		OwnerWidget->SelectSetEffectByIndex(EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::Item:
		OwnerWidget->SelectItemByIndex(EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::Token:
	default:
		OwnerWidget->SelectTokenByIndex(EntryIndex);
		break;
	}
}

void UMA_LevelUpStatEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UpgradeButton)
	{
		UpgradeButton->OnAutoButtonClicked.RemoveDynamic(this, &UMA_LevelUpStatEntryWidget::HandleUpgradeButtonClicked);
		UpgradeButton->OnAutoButtonClicked.AddDynamic(this, &UMA_LevelUpStatEntryWidget::HandleUpgradeButtonClicked);
	}

	RefreshLevelUpStatEntry();
}

void UMA_LevelUpStatEntryWidget::InitializeLevelUpStatEntry(UMA_RunOverviewWidget* InOwnerWidget, const FMA_LevelUpStatEntry& InEntry)
{
	OwnerWidget = InOwnerWidget;
	Entry = InEntry;
	RefreshLevelUpStatEntry();
}

void UMA_LevelUpStatEntryWidget::RefreshLevelUpStatEntry()
{
	if (DisplayNameText)
	{
		DisplayNameText->SetText(Entry.DisplayName);
	}

	if (DescriptionText)
	{
		DescriptionText->SetText(Entry.Description);
	}

	UGameInstance* GameInstance = OwnerWidget ? OwnerWidget->GetGameInstance() : nullptr;
	const UMA_RunSubsystem* RunSubsystem = GameInstance ? GameInstance->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	const int32 Rank = RunSubsystem ? RunSubsystem->GetLevelUpStatRank(Entry.StatTag) : 0;
	const int32 Cost = FMath::Max(1, Entry.StatPointCost);
	const bool bAtMaxRank = Entry.MaxRank > 0 && Rank >= Entry.MaxRank;
	const bool bCanUpgrade = RunSubsystem && RunSubsystem->CanUpgradeLevelUpStat(Entry.StatTag);

	if (RankText)
	{
		RankText->SetText(Entry.MaxRank > 0
			? FText::Format(FText::FromString(TEXT("{0}/{1}")), FText::AsNumber(Rank), FText::AsNumber(Entry.MaxRank))
			: FText::AsNumber(Rank));
	}

	if (CostText)
	{
		CostText->SetText(bAtMaxRank
			? NSLOCTEXT("MA_LevelUpStatEntryWidget", "MaxRank", "MAX")
			: FText::AsNumber(Cost));
	}

	if (IconImage)
	{
		if (UTexture2D* LoadedIcon = Entry.Icon.LoadSynchronous())
		{
			IconImage->SetBrushFromTexture(LoadedIcon, true);
			IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			IconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (UpgradeButton)
	{
		UpgradeButton->SetButtonEnabled(bCanUpgrade);
	}
}

void UMA_LevelUpStatEntryWidget::HandleUpgradeButtonClicked()
{
	if (!OwnerWidget || !Entry.StatTag.IsValid())
	{
		return;
	}

	if (OwnerWidget->UpgradeLevelUpStat(Entry.StatTag))
	{
		RefreshLevelUpStatEntry();
	}
}
