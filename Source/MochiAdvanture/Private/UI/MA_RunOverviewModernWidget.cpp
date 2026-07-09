#include "UI/MA_RunOverviewModernWidget.h"

#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_RunMapWidget.h"
#include "UI/MA_RunRewardDetailsWidget.h"

namespace
{
	FText MakeModernFloatText(float Value)
	{
		FNumberFormattingOptions NumberFormat;
		NumberFormat.SetMinimumFractionalDigits(1);
		NumberFormat.SetMaximumFractionalDigits(1);
		return FText::AsNumber(Value, &NumberFormat);
	}

	FText MakeModernMultiplierText(float Value)
	{
		FNumberFormattingOptions NumberFormat;
		NumberFormat.SetMinimumFractionalDigits(2);
		NumberFormat.SetMaximumFractionalDigits(2);
		return FText::AsNumber(Value, &NumberFormat);
	}

	void SetModernFloatText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(MakeModernFloatText(Value));
		}
	}

	void SetModernMultiplierText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(MakeModernMultiplierText(Value));
		}
	}

	void SetModernRoundedText(UTextBlock* TextBlock, float Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(FText::AsNumber(FMath::RoundToInt(Value)));
		}
	}

	void SetModernIntText(UTextBlock* TextBlock, int32 Value)
	{
		if (TextBlock)
		{
			TextBlock->SetText(FText::AsNumber(Value));
		}
	}

	void ConfigureModernText(UTextBlock* TextBlock, int32 FontSize, const FLinearColor& Color)
	{
		if (!TextBlock)
		{
			return;
		}

		FSlateFontInfo FontInfo = TextBlock->GetFont();
		FontInfo.Size = FontSize;
		TextBlock->SetFont(FontInfo);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	FString GetModernTokenFallbackDisplayName(const FGameplayTag& TokenTag)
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

	FText MakeModernSignedCountText(int32 Count)
	{
		return FText::FromString(FString::Printf(TEXT("%+d"), Count));
	}

	const FName ModernSetTokenNames[] =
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

	bool IsModernSetTierToken(const FGameplayTag& TokenTag)
	{
		static const FGameplayTag SetTierRoot = FGameplayTag::RequestGameplayTag(TEXT("Set.Tier"), false);
		return TokenTag.IsValid() && SetTierRoot.IsValid() && TokenTag.MatchesTag(SetTierRoot);
	}

	void ApplyModernPayloadDisplayData(FMA_RunOverviewTokenEntry& Entry, const FMA_RewardTokenPayload* Payload)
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

void UMA_RunOverviewModernWidget::NativeConstruct()
{
	Super::NativeConstruct();
}

void UMA_RunOverviewModernWidget::RefreshRunOverview()
{
	CacheSetOverviewEntries();
	CacheCollectedItemEntries();
	RefreshStatTexts();
	RefreshLevelUpStatPointText();
	RebuildLevelUpStatEntryList();
	RebuildSetTokenButtonList();
	RebuildSetEffectButtonList();
	RebuildItemButtonList();
	RefreshTabVisibility();

	if (BuildItemCountText)
	{
		BuildItemCountText->SetText(FText::AsNumber(ModernSetEffectEntries.Num()));
	}
	if (ItemCountText)
	{
		ItemCountText->SetText(FText::AsNumber(ModernItemEntries.Num()));
	}

	if (ModernSetEffectEntries.IsValidIndex(0))
	{
		SelectSetEffectByIndex(0);
	}
	else
	{
		int32 FirstOwnedTokenIndex = INDEX_NONE;
		for (int32 Index = 0; Index < ModernSetTokenEntries.Num(); ++Index)
		{
			if (ModernSetTokenEntries[Index].TotalCount != 0)
			{
				FirstOwnedTokenIndex = Index;
				break;
			}
		}

		SelectSetTokenByIndex(FirstOwnedTokenIndex != INDEX_NONE ? FirstOwnedTokenIndex : 0);
	}

	if (ModernItemEntries.IsValidIndex(0))
	{
		SelectItemByIndex(0);
	}
	else if (ItemDetailsWidget)
	{
		ItemDetailsWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewModernWidget::SelectRewardByIndex(int32 RewardIndex)
{
	SelectTokenByIndex(RewardIndex);
}

void UMA_RunOverviewModernWidget::SelectTokenByIndex(int32 TokenIndex)
{
	if (ModernSetEffectEntries.IsValidIndex(TokenIndex))
	{
		SelectSetEffectByIndex(TokenIndex);
		return;
	}

	SelectSetTokenByIndex(TokenIndex);
}

void UMA_RunOverviewModernWidget::SelectSetTokenByIndex(int32 TokenIndex)
{
	if (!ModernSetTokenEntries.IsValidIndex(TokenIndex) || !RewardDetailsWidget)
	{
		return;
	}

	SelectedSetTokenIndex = TokenIndex;
	SelectedSetEffectIndex = INDEX_NONE;

	RewardDetailsWidget->SetRewardInfo(MakeRewardInfoFromTokenEntry(ModernSetTokenEntries[TokenIndex]));
	RewardDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(ESlateVisibility::Collapsed);
	}

	RefreshEntrySelectionVisuals();
}

void UMA_RunOverviewModernWidget::SelectSetEffectByIndex(int32 SetEffectIndex)
{
	if (!ModernSetEffectEntries.IsValidIndex(SetEffectIndex) || !RewardDetailsWidget)
	{
		return;
	}

	SelectedSetEffectIndex = SetEffectIndex;
	SelectedSetTokenIndex = INDEX_NONE;

	RewardDetailsWidget->SetRewardInfo(MakeRewardInfoFromTokenEntry(ModernSetEffectEntries[SetEffectIndex]));
	RewardDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyRewardText)
	{
		EmptyRewardText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (EmptySetEffectText)
	{
		EmptySetEffectText->SetVisibility(ESlateVisibility::Collapsed);
	}

	RefreshEntrySelectionVisuals();
}

void UMA_RunOverviewModernWidget::SelectItemByIndex(int32 ItemIndex)
{
	if (!ModernItemEntries.IsValidIndex(ItemIndex) || !ItemDetailsWidget)
	{
		return;
	}

	SelectedItemIndex = ItemIndex;
	ItemDetailsWidget->SetRewardInfo(ModernItemEntries[ItemIndex].RewardInfo);
	ItemDetailsWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (EmptyItemText)
	{
		EmptyItemText->SetVisibility(ESlateVisibility::Collapsed);
	}

	RefreshEntrySelectionVisuals();
}

void UMA_RunOverviewModernWidget::SelectOverviewTab(EMA_RunOverviewTab NewTab)
{
	ModernActiveTab = NewTab;
	RefreshTabVisibility();

	if (ModernActiveTab == EMA_RunOverviewTab::Map)
	{
		RefreshMapPreview();
	}
}

void UMA_RunOverviewModernWidget::CacheSetOverviewEntries()
{
	ModernSetTokenEntries.Reset();
	ModernSetEffectEntries.Reset();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardTokenPayloadDataAsset* TokenData = Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;

	ModernSetTokenEntries.Reserve(UE_ARRAY_COUNT(ModernSetTokenNames));
	for (const FName& TokenName : ModernSetTokenNames)
	{
		const FGameplayTag TokenTag = FGameplayTag::RequestGameplayTag(TokenName, false);
		if (!TokenTag.IsValid())
		{
			continue;
		}

		FMA_RunOverviewTokenEntry Entry;
		Entry.TokenTag = TokenTag;
		Entry.TotalCount = RunState.CollectedRewardTokenCounts.FindRef(TokenTag);
		Entry.DisplayName = FText::FromString(GetModernTokenFallbackDisplayName(TokenTag));

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		ApplyModernPayloadDisplayData(Entry, Payload);
		ModernSetTokenEntries.Add(Entry);
	}

	for (const TPair<FGameplayTag, int32>& TokenPair : RunState.CollectedRewardTokenCounts)
	{
		const FGameplayTag& TokenTag = TokenPair.Key;
		const int32 Count = TokenPair.Value;
		if (!IsModernSetTierToken(TokenTag) || Count == 0)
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
		Entry.DisplayName = FText::FromString(GetModernTokenFallbackDisplayName(TokenTag));
		ApplyModernPayloadDisplayData(Entry, Payload);
		ModernSetEffectEntries.Add(Entry);
	}

	ModernSetEffectEntries.Sort([](const FMA_RunOverviewTokenEntry& A, const FMA_RunOverviewTokenEntry& B)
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

void UMA_RunOverviewModernWidget::CacheCollectedItemEntries()
{
	ModernItemEntries.Reset();

	UMA_RunSubsystem* RunSubsystem = GetRunSubsystem();
	if (!RunSubsystem)
	{
		return;
	}

	const FRunState& RunState = RunSubsystem->GetRunState();
	ModernItemEntries.Reserve(RunState.CollectedRewardInfos.Num());
	for (int32 Index = 0; Index < RunState.CollectedRewardInfos.Num(); ++Index)
	{
		FMA_RunOverviewItemEntry& Entry = ModernItemEntries.AddDefaulted_GetRef();
		Entry.RewardInfo = RunState.CollectedRewardInfos[Index];
		Entry.CollectedIndex = Index;
	}
}

void UMA_RunOverviewModernWidget::RefreshStatTexts() const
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

	SetModernRoundedText(MaxHealthPreClampText, PreClampStats.MaxHealth);
	SetModernMultiplierText(MaxHealthMultiplierText, Multipliers.MaxHealth);
	SetModernMultiplierText(MaxHealthFinalMultiplierText, FinalMultipliers.MaxHealth);
	SetModernRoundedText(MaxHealthFinalText, FinalStats.MaxHealth);

	SetModernFloatText(DamagePreClampText, PreClampStats.Damage);
	SetModernMultiplierText(DamageMultiplierText, Multipliers.Damage);
	SetModernMultiplierText(DamageFinalMultiplierText, FinalMultipliers.Damage);
	SetModernFloatText(DamageFinalText, FinalStats.Damage);

	SetModernFloatText(AttackSpeedPreClampText, PreClampStats.AttackSpeed);
	SetModernMultiplierText(AttackSpeedMultiplierText, Multipliers.AttackSpeed);
	SetModernMultiplierText(AttackSpeedFinalMultiplierText, FinalMultipliers.AttackSpeed);
	SetModernFloatText(AttackSpeedFinalText, FinalStats.AttackSpeed);

	SetModernFloatText(DodgeCooldownPreClampText, PreClampStats.SkillCooldown);
	SetModernMultiplierText(DodgeCooldownMultiplierText, Multipliers.SkillCooldown);
	SetModernMultiplierText(DodgeCooldownFinalMultiplierText, FinalMultipliers.SkillCooldown);
	SetModernFloatText(DodgeCooldownFinalText, FinalStats.SkillCooldown);
	SetModernFloatText(SkillCooldownPreClampText, PreClampStats.SkillCooldown);
	SetModernMultiplierText(SkillCooldownMultiplierText, Multipliers.SkillCooldown);
	SetModernMultiplierText(SkillCooldownFinalMultiplierText, FinalMultipliers.SkillCooldown);
	SetModernFloatText(SkillCooldownFinalText, FinalStats.SkillCooldown);

	SetModernRoundedText(ProjectileSpeedPreClampText, PreClampStats.ProjectileSpeed);
	SetModernMultiplierText(ProjectileSpeedMultiplierText, Multipliers.ProjectileSpeed);
	SetModernMultiplierText(ProjectileSpeedFinalMultiplierText, FinalMultipliers.ProjectileSpeed);
	SetModernRoundedText(ProjectileSpeedFinalText, FinalStats.ProjectileSpeed);

	SetModernRoundedText(RangePreClampText, PreClampStats.Range);
	SetModernMultiplierText(RangeMultiplierText, Multipliers.Range);
	SetModernMultiplierText(RangeFinalMultiplierText, FinalMultipliers.Range);
	SetModernRoundedText(RangeFinalText, FinalStats.Range);

	SetModernIntText(ProjectileCountPreClampText, PreClampStats.ProjectileCount);
	SetModernMultiplierText(ProjectileCountMultiplierText, Multipliers.ProjectileCount);
	SetModernMultiplierText(ProjectileCountFinalMultiplierText, FinalMultipliers.ProjectileCount);
	SetModernIntText(ProjectileCountFinalText, FinalStats.ProjectileCount);

	SetModernFloatText(SpreadAnglePreClampText, PreClampStats.SpreadAngle);
	SetModernMultiplierText(SpreadAngleMultiplierText, Multipliers.SpreadAngle);
	SetModernMultiplierText(SpreadAngleFinalMultiplierText, FinalMultipliers.SpreadAngle);
	SetModernFloatText(SpreadAngleFinalText, FinalStats.SpreadAngle);

	SetModernRoundedText(MaxSpeedPreClampText, PreClampStats.MaxSpeed);
	SetModernMultiplierText(MaxSpeedMultiplierText, Multipliers.MaxSpeed);
	SetModernMultiplierText(MaxSpeedFinalMultiplierText, FinalMultipliers.MaxSpeed);
	SetModernRoundedText(MaxSpeedFinalText, FinalStats.MaxSpeed);

	SetModernFloatText(ProjectileScalePreClampText, PreClampStats.ProjectileScale);
	SetModernMultiplierText(ProjectileScaleMultiplierText, Multipliers.ProjectileScale);
	SetModernMultiplierText(ProjectileScaleFinalMultiplierText, FinalMultipliers.ProjectileScale);
	SetModernFloatText(ProjectileScaleFinalText, FinalStats.ProjectileScale);

	SetModernIntText(PiercePreClampText, PreClampStats.Pierce);
	SetModernMultiplierText(PierceMultiplierText, Multipliers.Pierce);
	SetModernMultiplierText(PierceFinalMultiplierText, FinalMultipliers.Pierce);
	SetModernIntText(PierceFinalText, FinalStats.Pierce);
}

void UMA_RunOverviewModernWidget::RefreshMapPreview()
{
	if (!MapWidget)
	{
		return;
	}

	MapWidget->SetReadOnly(true);
	MapWidget->RefreshRunMap();
}

void UMA_RunOverviewModernWidget::RefreshTabVisibility()
{
	if (SetTabPanel)
	{
		SetTabPanel->SetVisibility(ModernActiveTab == EMA_RunOverviewTab::Set ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (StatsTabPanel)
	{
		StatsTabPanel->SetVisibility(ModernActiveTab == EMA_RunOverviewTab::Stats ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ItemsTabPanel)
	{
		ItemsTabPanel->SetVisibility(ModernActiveTab == EMA_RunOverviewTab::Items ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (MapTabPanel)
	{
		MapTabPanel->SetVisibility(ModernActiveTab == EMA_RunOverviewTab::Map ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewModernWidget::RebuildSetTokenButtonList()
{
	SetTokenButtons.Reset();
	if (!SetTokenBox)
	{
		return;
	}

	SetTokenBox->ClearChildren();
	for (int32 Index = 0; Index < ModernSetTokenEntries.Num(); ++Index)
	{
		AddSetTokenButton(ModernSetTokenEntries[Index], Index);
	}
}

void UMA_RunOverviewModernWidget::RebuildSetEffectButtonList()
{
	SetEffectButtons.Reset();
	UWrapBox* TargetBox = SetEffectBox ? SetEffectBox.Get() : RewardIconBox.Get();
	if (!TargetBox)
	{
		return;
	}

	TargetBox->ClearChildren();
	for (int32 Index = 0; Index < ModernSetEffectEntries.Num(); ++Index)
	{
		AddSetEffectButton(ModernSetEffectEntries[Index], Index);
	}

	const bool bHasEffects = !ModernSetEffectEntries.IsEmpty();
	if (EmptySetEffectText)
	{
		EmptySetEffectText->SetVisibility(bHasEffects ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void UMA_RunOverviewModernWidget::RebuildItemButtonList()
{
	ItemButtons.Reset();
	if (!ItemBox)
	{
		return;
	}

	ItemBox->ClearChildren();
	for (int32 Index = 0; Index < ModernItemEntries.Num(); ++Index)
	{
		AddItemButton(ModernItemEntries[Index], Index);
	}

	if (EmptyItemText)
	{
		EmptyItemText->SetVisibility(ModernItemEntries.IsEmpty() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMA_RunOverviewModernWidget::AddSetTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex)
{
	if (!SetTokenBox)
	{
		return;
	}

	UMA_RunRewardIconButton* Button = CreateModernEntryButton(
		EMA_RunOverviewButtonEntryType::SetToken,
		TokenIndex,
		TokenEntry.DisplayName,
		MakeModernSignedCountText(TokenEntry.TotalCount),
		TokenEntry.Icon,
		SetTokenSlotSize,
		TokenEntry.TotalCount == 0);
	if (!Button)
	{
		return;
	}

	SetTokenButtons.Add(Button);
	SetTokenBox->AddChild(Button);
}

void UMA_RunOverviewModernWidget::AddSetEffectButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 SetEffectIndex)
{
	UWrapBox* TargetBox = SetEffectBox ? SetEffectBox.Get() : RewardIconBox.Get();
	if (!TargetBox)
	{
		return;
	}

	UMA_RunRewardIconButton* Button = CreateModernEntryButton(
		EMA_RunOverviewButtonEntryType::SetEffect,
		SetEffectIndex,
		TokenEntry.DisplayName,
		MakeModernSignedCountText(TokenEntry.TotalCount),
		TokenEntry.Icon,
		SetEffectSlotSize,
		false);
	if (!Button)
	{
		return;
	}

	SetEffectButtons.Add(Button);
	TargetBox->AddChild(Button);
}

void UMA_RunOverviewModernWidget::AddItemButton(const FMA_RunOverviewItemEntry& ItemEntry, int32 ItemIndex)
{
	if (!ItemBox)
	{
		return;
	}

	const FText Title = ItemEntry.RewardInfo.ItemName.IsEmpty()
		? FText::Format(FText::FromString(TEXT("Item {0}")), FText::AsNumber(ItemEntry.CollectedIndex + 1))
		: ItemEntry.RewardInfo.ItemName;
	const FText Subtitle = UEnum::GetDisplayValueAsText(ItemEntry.RewardInfo.Rarity);

	UMA_RunRewardIconButton* Button = CreateModernEntryButton(
		EMA_RunOverviewButtonEntryType::Item,
		ItemIndex,
		Title,
		Subtitle,
		ItemEntry.RewardInfo.Icon,
		ItemSlotSize,
		false);
	if (!Button)
	{
		return;
	}

	ItemButtons.Add(Button);
	ItemBox->AddChild(Button);
}

void UMA_RunOverviewModernWidget::RefreshEntrySelectionVisuals()
{
	for (int32 Index = 0; Index < SetTokenButtons.Num(); ++Index)
	{
		const bool bInactive = ModernSetTokenEntries.IsValidIndex(Index) && ModernSetTokenEntries[Index].TotalCount == 0;
		ApplyButtonVisualState(SetTokenButtons[Index], Index == SelectedSetTokenIndex, bInactive);
	}

	for (int32 Index = 0; Index < SetEffectButtons.Num(); ++Index)
	{
		ApplyButtonVisualState(SetEffectButtons[Index], Index == SelectedSetEffectIndex, false);
	}

	for (int32 Index = 0; Index < ItemButtons.Num(); ++Index)
	{
		ApplyButtonVisualState(ItemButtons[Index], Index == SelectedItemIndex, false);
	}
}

void UMA_RunOverviewModernWidget::ApplyButtonVisualState(UMA_RunRewardIconButton* Button, bool bSelected, bool bInactive) const
{
	if (!Button)
	{
		return;
	}

	Button->SetBackgroundColor(bSelected ? EntrySelectedColor : (bInactive ? EntryInactiveColor : EntryNormalColor));
	Button->SetRenderOpacity(bInactive && !bSelected ? 0.56f : 1.f);
	Button->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Button->SetRenderScale(bSelected ? FVector2D(1.04f, 1.04f) : FVector2D(1.f, 1.f));
}

FMA_RewardItemInfo UMA_RunOverviewModernWidget::MakeRewardInfoFromTokenEntry(const FMA_RunOverviewTokenEntry& TokenEntry) const
{
	FMA_RewardItemInfo Info;
	Info.ItemName = FText::Format(
		FText::FromString(TEXT("{0} ({1})")),
		TokenEntry.DisplayName,
		MakeModernSignedCountText(TokenEntry.TotalCount));
	Info.Description = TokenEntry.Description;
	Info.Icon = TokenEntry.Icon;
	Info.Rarity = EMA_RewardRarity::None;
	return Info;
}

UMA_RunRewardIconButton* UMA_RunOverviewModernWidget::CreateModernEntryButton(
	EMA_RunOverviewButtonEntryType EntryType,
	int32 EntryIndex,
	const FText& Title,
	const FText& Subtitle,
	const TSoftObjectPtr<UTexture2D>& Icon,
	const FVector2D& SlotSize,
	bool bInactive)
{
	UMA_RunRewardIconButton* Button = NewObject<UMA_RunRewardIconButton>(this);
	if (!Button)
	{
		return nullptr;
	}

	switch (EntryType)
	{
	case EMA_RunOverviewButtonEntryType::SetToken:
		Button->InitializeSetTokenButton(this, EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::SetEffect:
		Button->InitializeSetEffectButton(this, EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::Item:
		Button->InitializeItemButton(this, EntryIndex);
		break;
	case EMA_RunOverviewButtonEntryType::Token:
	default:
		Button->InitializeTokenButton(this, EntryIndex);
		break;
	}

	Button->SetBackgroundColor(bInactive ? EntryInactiveColor : EntryNormalColor);

	USizeBox* SizeBox = NewObject<USizeBox>(Button);
	SizeBox->SetWidthOverride(SlotSize.X);
	SizeBox->SetHeightOverride(SlotSize.Y);

	UBorder* CardBorder = NewObject<UBorder>(SizeBox);
	CardBorder->SetBrushColor(bInactive ? EntryInactiveColor : EntryNormalColor);
	CardBorder->SetPadding(FMargin(8.f, 6.f));
	CardBorder->SetVisibility(ESlateVisibility::HitTestInvisible);

	UHorizontalBox* Row = NewObject<UHorizontalBox>(CardBorder);
	Row->SetVisibility(ESlateVisibility::HitTestInvisible);

	USizeBox* IconSizeBox = NewObject<USizeBox>(Row);
	IconSizeBox->SetWidthOverride(EntryIconSize.X);
	IconSizeBox->SetHeightOverride(EntryIconSize.Y);

	if (UTexture2D* LoadedIcon = Icon.LoadSynchronous())
	{
		UImage* IconImage = NewObject<UImage>(IconSizeBox);
		IconImage->SetBrushFromTexture(LoadedIcon, true);
		IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		IconSizeBox->AddChild(IconImage);
	}
	else
	{
		UTextBlock* FallbackText = NewObject<UTextBlock>(IconSizeBox);
		const FString TitleString = Title.ToString();
		FallbackText->SetText(FText::FromString(TitleString.IsEmpty() ? TEXT("?") : TitleString.Left(1)));
		ConfigureModernText(FallbackText, 20, bInactive ? EntryMutedTextColor : EntryTextColor);
		IconSizeBox->AddChild(FallbackText);
	}

	if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(IconSizeBox))
	{
		IconSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}

	UVerticalBox* TextColumn = NewObject<UVerticalBox>(Row);
	TextColumn->SetVisibility(ESlateVisibility::HitTestInvisible);

	UTextBlock* TitleText = NewObject<UTextBlock>(TextColumn);
	TitleText->SetText(Title);
	ConfigureModernText(TitleText, SlotSize.Y <= 76.f ? 12 : 14, bInactive ? EntryMutedTextColor : EntryTextColor);
	TextColumn->AddChildToVerticalBox(TitleText);

	UTextBlock* SubtitleText = NewObject<UTextBlock>(TextColumn);
	SubtitleText->SetText(Subtitle);
	ConfigureModernText(SubtitleText, 12, bInactive ? EntryMutedTextColor : EntryTextColor);
	if (UVerticalBoxSlot* SubtitleSlot = TextColumn->AddChildToVerticalBox(SubtitleText))
	{
		SubtitleSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}

	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(TextColumn))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}

	CardBorder->AddChild(Row);
	SizeBox->AddChild(CardBorder);
	Button->AddChild(SizeBox);
	return Button;
}

UMA_RunSubsystem* UMA_RunOverviewModernWidget::GetRunSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UMA_RunSubsystem>();
	}

	return nullptr;
}

AMA_PlayerStateBase* UMA_RunOverviewModernWidget::GetOwningMAPlayerState() const
{
	const APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return nullptr;
	}

	return PC->GetPlayerState<AMA_PlayerStateBase>();
}
