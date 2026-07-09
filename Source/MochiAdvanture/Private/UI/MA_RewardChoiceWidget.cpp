#include "UI/MA_RewardChoiceWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Contents/MA_ElementVisualData.h"
#include "Contents/MA_RarityColorData.h"
#include "Contents/MA_RewardGrantTypes.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"
#include "Contents/MA_SetEffectDataAsset.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Subsystem/MA_RunSubsystem.h"

namespace
{
	struct FMARewardChoiceSetTokenEntry
	{
		FGameplayTag TokenTag;
		int32 Count = 0;
		FText DisplayName;
		TSoftObjectPtr<UTexture2D> Icon;
		int32 DisplayPriority = 0;
		int32 CurrentCount = 0;
		int32 NewCount = 0;
		int32 NextTierRequiredCount = 0;
		FText NextTierName;
	};

	struct FMARewardChoiceEffectTokenEntry
	{
		FGameplayTag TokenTag;
		int32 Count = 0;
		FText DisplayName;
		int32 DisplayPriority = 0;
		int32 CurrentCount = 0;
		int32 NewCount = 0;
	};

	float SmoothStep01(float Progress)
	{
		const float ClampedProgress = FMath::Clamp(Progress, 0.f, 1.f);
		return ClampedProgress * ClampedProgress * (3.f - 2.f * ClampedProgress);
	}

	float ResolveSquishyScale(float Progress, float StartScale, float OvershootScale)
	{
		const float ClampedProgress = FMath::Clamp(Progress, 0.f, 1.f);
		if (ClampedProgress < 0.58f)
		{
			const float RiseProgress = SmoothStep01(ClampedProgress / 0.58f);
			return FMath::Lerp(StartScale, OvershootScale, RiseProgress);
		}

		if (ClampedProgress < 0.82f)
		{
			const float SettleProgress = SmoothStep01((ClampedProgress - 0.58f) / 0.24f);
			return FMath::Lerp(OvershootScale, 0.975f, SettleProgress);
		}

		const float FinishProgress = SmoothStep01((ClampedProgress - 0.82f) / 0.18f);
		return FMath::Lerp(0.975f, 1.f, FinishProgress);
	}

	float ResolveExitSelectedScale(float Progress, float PulseScale, float EndScale)
	{
		const float ClampedProgress = FMath::Clamp(Progress, 0.f, 1.f);
		if (ClampedProgress < 0.35f)
		{
			const float PulseProgress = SmoothStep01(ClampedProgress / 0.35f);
			return FMath::Lerp(1.f, PulseScale, PulseProgress);
		}

		const float SettleProgress = SmoothStep01((ClampedProgress - 0.35f) / 0.65f);
		return FMath::Lerp(PulseScale, EndScale, SettleProgress);
	}

	FString GetRewardChoiceTokenFallbackDisplayName(const FGameplayTag& TokenTag)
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

	const FMA_SetEffectDefinition* FindRewardChoiceSetEffectDefinition(
		const UMA_SetEffectDataAsset* SetEffectData,
		const FGameplayTag& TokenTag)
	{
		if (!SetEffectData || !TokenTag.IsValid())
		{
			return nullptr;
		}

		for (const FMA_SetEffectDefinition& Definition : SetEffectData->SetEffects)
		{
			if (Definition.SetTokenTag == TokenTag)
			{
				return &Definition;
			}
		}

		return nullptr;
	}

	const FMA_SetEffectTier* FindRewardChoiceNextTier(
		const FMA_SetEffectDefinition* Definition,
		int32 CurrentCount)
	{
		const FMA_SetEffectTier* NextTier = nullptr;
		if (!Definition)
		{
			return nullptr;
		}

		for (const FMA_SetEffectTier& Tier : Definition->Tiers)
		{
			if (Tier.RequiredCount > CurrentCount &&
				(!NextTier || Tier.RequiredCount < NextTier->RequiredCount))
			{
				NextTier = &Tier;
			}
		}

		return NextTier;
	}

	FText ResolveRewardChoicePayloadDisplayName(
		const FGameplayTag& PayloadToken,
		const UMA_RewardTokenPayloadDataAsset* TokenData)
	{
		const FMA_RewardTokenPayload* Payload = TokenData && PayloadToken.IsValid()
			? TokenData->TokenPayloads.Find(PayloadToken)
			: nullptr;
		if (Payload && !Payload->DisplayName.IsEmpty())
		{
			return Payload->DisplayName;
		}

		return FText::FromString(GetRewardChoiceTokenFallbackDisplayName(PayloadToken));
	}

	FText ResolveRewardChoiceNextTierName(
		const FMA_SetEffectDefinition* Definition,
		const UMA_RewardTokenPayloadDataAsset* TokenData,
		int32 CurrentCount)
	{
		const FMA_SetEffectTier* NextTier = FindRewardChoiceNextTier(Definition, CurrentCount);
		if (!NextTier || !NextTier->GrantedPayloadToken.IsValid())
		{
			return FText::GetEmpty();
		}

		return ResolveRewardChoicePayloadDisplayName(NextTier->GrantedPayloadToken, TokenData);
	}

	TArray<FMARewardChoiceSetTokenEntry> BuildRewardChoiceSetTokenEntries(
		const TMap<FGameplayTag, int32>& SetTokens,
		UMA_RunSubsystem* RunSubsystem,
		const UMA_RewardTokenPayloadDataAsset* TokenData,
		const UMA_SetEffectDataAsset* SetEffectData)
	{
		TArray<FMARewardChoiceSetTokenEntry> Entries;
		if (SetTokens.IsEmpty())
		{
			return Entries;
		}

		const FGameplayTag SetTokenRoot = FGameplayTag::RequestGameplayTag(TEXT("Set.Token"), false);

		for (const TPair<FGameplayTag, int32>& TokenPair : SetTokens)
		{
			const FGameplayTag& TokenTag = TokenPair.Key;
			const int32 Count = TokenPair.Value;
			if (!TokenTag.IsValid() || Count == 0 || !SetTokenRoot.IsValid() || !TokenTag.MatchesTag(SetTokenRoot))
			{
				continue;
			}

			const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;

			FMARewardChoiceSetTokenEntry Entry;
			Entry.TokenTag = TokenTag;
			Entry.Count = Count;
			Entry.DisplayName = Payload && !Payload->DisplayName.IsEmpty()
				? Payload->DisplayName
				: FText::FromString(GetRewardChoiceTokenFallbackDisplayName(TokenTag));
			if (Payload)
			{
				Entry.Icon = Payload->Icon;
			}
			Entry.DisplayPriority = Payload ? Payload->DisplayPriority : 0;
			Entry.CurrentCount = RunSubsystem
				? RunSubsystem->GetRunState().CollectedRewardTokenCounts.FindRef(TokenTag)
				: 0;
			Entry.NewCount = Entry.CurrentCount + Count;
			const FMA_SetEffectDefinition* Definition = FindRewardChoiceSetEffectDefinition(SetEffectData, TokenTag);
			if (const FMA_SetEffectTier* NextTier = FindRewardChoiceNextTier(Definition, Entry.CurrentCount))
			{
				Entry.NextTierRequiredCount = NextTier->RequiredCount;
				Entry.NextTierName = ResolveRewardChoiceNextTierName(Definition, TokenData, Entry.CurrentCount);
			}
			Entries.Add(Entry);
		}

		Entries.Sort([](const FMARewardChoiceSetTokenEntry& A, const FMARewardChoiceSetTokenEntry& B)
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

		return Entries;
	}

	int32 CountCollectedEffectToken(UMA_RunSubsystem* RunSubsystem, const FGameplayTag& TokenTag)
	{
		if (!RunSubsystem || !TokenTag.IsValid())
		{
			return 0;
		}

		int32 Count = 0;
		for (const TSoftClassPtr<AMA_RoomRewardActor>& CollectedClass : RunSubsystem->GetRunState().CollectedRewardClasses)
		{
			UClass* RewardActorClass = CollectedClass.LoadSynchronous();
			const AMA_RoomRewardActor* RewardCDO = RewardActorClass
				? RewardActorClass->GetDefaultObject<AMA_RoomRewardActor>()
				: nullptr;
			if (!RewardCDO)
			{
				continue;
			}

			Count += RewardCDO->GetEffectTokens().FindRef(TokenTag);
		}

		return Count;
	}

	TArray<FMARewardChoiceEffectTokenEntry> BuildRewardChoiceEffectTokenEntries(
		const FMA_ResolvedReward& Reward,
		UMA_RunSubsystem* RunSubsystem,
		const UMA_RewardTokenPayloadDataAsset* TokenData)
	{
		TArray<FMARewardChoiceEffectTokenEntry> Entries;

		for (const TPair<FGameplayTag, int32>& TokenPair : Reward.EffectTokens)
		{
			const FGameplayTag& TokenTag = TokenPair.Key;
			const int32 Count = TokenPair.Value;
			if (!TokenTag.IsValid() || Count == 0)
			{
				continue;
			}

			const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;

			FMARewardChoiceEffectTokenEntry Entry;
			Entry.TokenTag = TokenTag;
			Entry.Count = Count;
			Entry.DisplayName = Payload && !Payload->DisplayName.IsEmpty()
				? Payload->DisplayName
				: FText::FromString(GetRewardChoiceTokenFallbackDisplayName(TokenTag));
			Entry.DisplayPriority = Payload ? Payload->DisplayPriority : 0;
			Entry.CurrentCount = CountCollectedEffectToken(RunSubsystem, TokenTag);
			Entry.NewCount = Entry.CurrentCount + Count;
			Entries.Add(Entry);
		}

		Entries.Sort([](const FMARewardChoiceEffectTokenEntry& A, const FMARewardChoiceEffectTokenEntry& B)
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

		return Entries;
	}

	FText MakeRewardChoiceSignedCountText(int32 Count)
	{
		return FText::FromString(FString::Printf(TEXT("%+d"), Count));
	}

	FText MakeRewardChoiceSignedWrappedCountText(int32 Count)
	{
		return FText::FromString(FString::Printf(TEXT("%+d"), Count));
	}

	FText MakeRewardChoiceEffectProgressLineText(const FMARewardChoiceEffectTokenEntry& Entry)
	{
		return FText::Format(
			FText::FromString(TEXT("{0}({1}) -> {0}({2})")),
			Entry.DisplayName,
			MakeRewardChoiceSignedWrappedCountText(Entry.CurrentCount),
			MakeRewardChoiceSignedWrappedCountText(Entry.NewCount));
	}

	FText MakeRewardChoiceEffectProgressText(const TArray<FMARewardChoiceEffectTokenEntry>& Entries)
	{
		FString ProgressString;
		for (int32 EntryIndex = 0; EntryIndex < Entries.Num(); ++EntryIndex)
		{
			if (EntryIndex > 0)
			{
				ProgressString += TEXT("\n");
			}

			ProgressString += MakeRewardChoiceEffectProgressLineText(Entries[EntryIndex]).ToString();
		}

		return FText::FromString(ProgressString);
	}

	FText MakeRewardChoiceCompactCountText(int32 Count, const FText& ProgressText)
	{
		if (ProgressText.IsEmpty())
		{
			return MakeRewardChoiceSignedCountText(Count);
		}

		return FText::Format(
			FText::FromString(TEXT("{0}\n{1}")),
			MakeRewardChoiceSignedCountText(Count),
			ProgressText);
	}

	FText MakeRewardChoiceSetTokenUnlockText(const TArray<FMARewardChoiceSetTokenEntry>& Entries)
	{
		FString UnlockString;
		for (int32 EntryIndex = 0; EntryIndex < Entries.Num(); ++EntryIndex)
		{
			const FMARewardChoiceSetTokenEntry& Entry = Entries[EntryIndex];
			if (EntryIndex > 0)
			{
				UnlockString += TEXT("\n");
			}

			if (Entry.NextTierRequiredCount <= 0)
			{
				UnlockString += FText::Format(
					FText::FromString(TEXT("{0}: 최대 단계")),
					Entry.DisplayName).ToString();
				continue;
			}

			if (Entry.NewCount >= Entry.NextTierRequiredCount)
			{
				UnlockString += FText::Format(
					FText::FromString(TEXT("해금: {0}")),
					Entry.NextTierName.IsEmpty() ? Entry.DisplayName : Entry.NextTierName).ToString();
				continue;
			}

			const int32 RemainingCount = FMath::Max(Entry.NextTierRequiredCount - Entry.CurrentCount, 0);
			UnlockString += FText::Format(
				FText::FromString(TEXT("{0}: 다음 세트 효과까지 {1}")),
				Entry.DisplayName,
				FText::AsNumber(RemainingCount)).ToString();
		}

		return FText::FromString(UnlockString);
	}
}

void UMA_RewardChoiceWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bConstructed = true;
	SetIsFocusable(true);
	CacheRewardDisplayData();
	CacheBaseRenderTransformsIfNeeded();
	BindChoiceButtons();
	RefreshChoiceDisplays();
	PlayIntroAnimation();
}

void UMA_RewardChoiceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	switch (AnimationState)
	{
	case ERewardChoiceAnimationState::Intro:
		ApplyIntroAnimation(InDeltaTime);
		break;
	case ERewardChoiceAnimationState::Exit:
		ApplyExitAnimation(InDeltaTime);
		break;
	default:
		break;
	}
}

void UMA_RewardChoiceWidget::InitializeRewardChoices(
	AMA_CharacterBase* InPlayer,
	const TArray<FMA_RewardChoiceEntry>& InChoices)
{
	Player = InPlayer;
	Choices = InChoices;

	if (bConstructed)
	{
		CacheRewardDisplayData();
		RefreshChoiceDisplays();
	}
	OnChoicesUpdated(Choices);
}

void UMA_RewardChoiceWidget::CacheRewardDisplayData()
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!Settings)
	{
		return;
	}

	if (!CachedTokenPayloadData)
	{
		CachedTokenPayloadData = Settings->RewardTokenPayloadData.LoadSynchronous();
	}

	if (!CachedElementVisualData)
	{
		CachedElementVisualData = Settings->ElementVisualData.LoadSynchronous();
	}

	if (!CachedRarityColorData)
	{
		CachedRarityColorData = Settings->RarityColorData.LoadSynchronous();
	}

	if (!CachedSetEffectData)
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UMA_RunSubsystem* RunSubsystem = GameInstance->GetSubsystem<UMA_RunSubsystem>())
			{
				CachedSetEffectData = RunSubsystem->GetSetEffectData();
			}
		}

		if (!CachedSetEffectData)
		{
			CachedSetEffectData = Settings->SetEffectData.LoadSynchronous();
		}
	}
}

void UMA_RewardChoiceWidget::BindChoiceButtons()
{
	if (ChoiceButton0)
	{
		ChoiceButton0->OnClicked.RemoveDynamic(this, &UMA_RewardChoiceWidget::HandleChoice0Clicked);
		ChoiceButton0->OnClicked.AddDynamic(this, &UMA_RewardChoiceWidget::HandleChoice0Clicked);
	}
	if (ChoiceButton1)
	{
		ChoiceButton1->OnClicked.RemoveDynamic(this, &UMA_RewardChoiceWidget::HandleChoice1Clicked);
		ChoiceButton1->OnClicked.AddDynamic(this, &UMA_RewardChoiceWidget::HandleChoice1Clicked);
	}
	if (ChoiceButton2)
	{
		ChoiceButton2->OnClicked.RemoveDynamic(this, &UMA_RewardChoiceWidget::HandleChoice2Clicked);
		ChoiceButton2->OnClicked.AddDynamic(this, &UMA_RewardChoiceWidget::HandleChoice2Clicked);
	}
}

void UMA_RewardChoiceWidget::RefreshChoiceDisplays()
{
	for (int32 i = 0; i < 3; ++i)
	{
		RefreshChoiceDisplay(i);
	}
}

void UMA_RewardChoiceWidget::RefreshChoiceDisplay(int32 Index)
{
	UButton* Buttons[] = { ChoiceButton0.Get(), ChoiceButton1.Get(), ChoiceButton2.Get() };
	UTextBlock* NameTexts[] = { ItemNameText0.Get(), ItemNameText1.Get(), ItemNameText2.Get() };
	UTextBlock* DescriptionTexts[] = { DescriptionText0.Get(), DescriptionText1.Get(), DescriptionText2.Get() };
	UTextBlock* DetailedDescriptionTexts[] = { DetailedDescriptionText0.Get(), DetailedDescriptionText1.Get(), DetailedDescriptionText2.Get() };
	UTextBlock* RarityTexts[] = { RarityLabelText0.Get(), RarityLabelText1.Get(), RarityLabelText2.Get() };
	UTextBlock* RewardTypeTexts[] = { RewardTypeText0.Get(), RewardTypeText1.Get(), RewardTypeText2.Get() };
	UTextBlock* FlavorTexts[] = { FlavorText0.Get(), FlavorText1.Get(), FlavorText2.Get() };
	UImage* IconImages[] = { ItemIconImage0.Get(), ItemIconImage1.Get(), ItemIconImage2.Get() };
	UBorder* RarityBorders[] = { RarityBorder0.Get(), RarityBorder1.Get(), RarityBorder2.Get() };
	UWidget* SetTokenPanels[] = { SetTokenPanel0.Get(), SetTokenPanel1.Get(), SetTokenPanel2.Get() };
	UTextBlock* SetTokenNameTexts[] = { SetTokenNameText0.Get(), SetTokenNameText1.Get(), SetTokenNameText2.Get() };
	UTextBlock* SetTokenCountTexts[] = { SetTokenCountText0.Get(), SetTokenCountText1.Get(), SetTokenCountText2.Get() };
	UTextBlock* SetTokenProgressTexts[] = { SetTokenProgressText0.Get(), SetTokenProgressText1.Get(), SetTokenProgressText2.Get() };
	UTextBlock* SetTokenUnlockTexts[] = { SetTokenUnlockText0.Get(), SetTokenUnlockText1.Get(), SetTokenUnlockText2.Get() };
	UImage* SetTokenIconImages[] = { SetTokenIconImage0.Get(), SetTokenIconImage1.Get(), SetTokenIconImage2.Get() };
	UBorder* SetTokenBorders[] = { SetTokenBorder0.Get(), SetTokenBorder1.Get(), SetTokenBorder2.Get() };

	if (!ensure(Index >= 0 && Index < 3))
	{
		return;
	}

	const bool bHasChoice = Choices.IsValidIndex(Index) && Choices[Index].Reward.IsValid();

	if (Buttons[Index])
	{
		Buttons[Index]->SetIsEnabled(bHasChoice && !bSelectionLocked);
		Buttons[Index]->SetVisibility(bHasChoice ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (!bHasChoice)
	{
		if (SetTokenPanels[Index])
		{
			SetTokenPanels[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenNameTexts[Index])
		{
			SetTokenNameTexts[Index]->SetText(FText::GetEmpty());
			SetTokenNameTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenCountTexts[Index])
		{
			SetTokenCountTexts[Index]->SetText(FText::GetEmpty());
			SetTokenCountTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenProgressTexts[Index])
		{
			SetTokenProgressTexts[Index]->SetText(FText::GetEmpty());
			SetTokenProgressTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenUnlockTexts[Index])
		{
			SetTokenUnlockTexts[Index]->SetText(FText::GetEmpty());
			SetTokenUnlockTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (RewardTypeTexts[Index])
		{
			RewardTypeTexts[Index]->SetText(FText::GetEmpty());
			RewardTypeTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	const FMA_RewardItemInfo& Info = Choices[Index].Reward.RewardInfo;
	UMA_RunSubsystem* RunSubsystem = nullptr;
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		RunSubsystem = GameInstance->GetSubsystem<UMA_RunSubsystem>();
	}
	const TArray<FMARewardChoiceSetTokenEntry> SetTokenEntries = BuildRewardChoiceSetTokenEntries(
		Choices[Index].Reward.SetTokens,
		RunSubsystem,
		CachedTokenPayloadData,
		CachedSetEffectData);
	const TArray<FMARewardChoiceEffectTokenEntry> EffectTokenEntries = BuildRewardChoiceEffectTokenEntries(
		Choices[Index].Reward,
		RunSubsystem,
		CachedTokenPayloadData);
	const FText EffectProgressText = MakeRewardChoiceEffectProgressText(EffectTokenEntries);
	const bool bHasEffectProgress = !EffectProgressText.IsEmpty();

	if (NameTexts[Index])
	{
		NameTexts[Index]->SetText(Info.ItemName);
	}

	if (DescriptionTexts[Index])
	{
		DescriptionTexts[Index]->SetText(Info.Description);
	}

	if (DetailedDescriptionTexts[Index])
	{
		const bool bHasDetailedDescription = !Info.DetailedDescription.IsEmpty();
		DetailedDescriptionTexts[Index]->SetText(Info.DetailedDescription);
		DetailedDescriptionTexts[Index]->SetVisibility(bHasDetailedDescription
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	FLinearColor RarityColor = FLinearColor::White;
	if (CachedRarityColorData)
	{
		RarityColor = CachedRarityColorData->GetColor(Info.Rarity);
	}

	if (RarityTexts[Index])
	{
		RarityTexts[Index]->SetText(UEnum::GetDisplayValueAsText(Info.Rarity));
		RarityTexts[Index]->SetColorAndOpacity(FSlateColor(RarityColor));
	}

	if (RewardTypeTexts[Index])
	{
		RewardTypeTexts[Index]->SetText(UEnum::GetDisplayValueAsText(Info.RewardType));
		RewardTypeTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (RarityBorders[Index])
	{
		RarityBorders[Index]->SetBrushColor(RarityColor);
	}

	if (FlavorTexts[Index])
	{
		const bool bHasFlavor = !Info.FlavorText.IsEmpty();
		FlavorTexts[Index]->SetText(Info.FlavorText);
		FlavorTexts[Index]->SetVisibility(bHasFlavor ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (IconImages[Index])
	{
		if (UTexture2D* LoadedIcon = Info.Icon.LoadSynchronous())
		{
			IconImages[Index]->SetBrushFromTexture(LoadedIcon, true);
			IconImages[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			IconImages[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (SetTokenPanels[Index])
	{
		SetTokenPanels[Index]->SetVisibility(SetTokenEntries.IsEmpty() && !bHasEffectProgress
			? ESlateVisibility::Collapsed
			: ESlateVisibility::SelfHitTestInvisible);
	}

	if (SetTokenEntries.IsEmpty())
	{
		if (SetTokenNameTexts[Index])
		{
			SetTokenNameTexts[Index]->SetText(FText::GetEmpty());
			SetTokenNameTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenCountTexts[Index])
		{
			SetTokenCountTexts[Index]->SetText(SetTokenProgressTexts[Index] || !bHasEffectProgress
				? FText::GetEmpty()
				: EffectProgressText);
			SetTokenCountTexts[Index]->SetVisibility(!SetTokenProgressTexts[Index] && bHasEffectProgress
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}
		if (SetTokenProgressTexts[Index])
		{
			SetTokenProgressTexts[Index]->SetText(EffectProgressText);
			SetTokenProgressTexts[Index]->SetVisibility(bHasEffectProgress
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}
		if (SetTokenUnlockTexts[Index])
		{
			SetTokenUnlockTexts[Index]->SetText(FText::GetEmpty());
			SetTokenUnlockTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (SetTokenIconImages[Index])
		{
			SetTokenIconImages[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	FLinearColor SetTokenColor = DefaultSetTokenColor;
	if (SetTokenEntries.Num() == 1)
	{
		bool bFoundElementColor = false;
		if (CachedElementVisualData)
		{
			bFoundElementColor = CachedElementVisualData->TryGetColorForSetToken(SetTokenEntries[0].TokenTag, SetTokenColor);
		}
		if (!bFoundElementColor)
		{
			if (const FLinearColor* FoundColor = SetTokenColors.Find(SetTokenEntries[0].TokenTag))
			{
				SetTokenColor = *FoundColor;
			}
		}
	}
	else
	{
		SetTokenColor = MultipleSetTokenColor;
	}

	if (SetTokenBorders[Index])
	{
		SetTokenBorders[Index]->SetBrushColor(SetTokenColor);
	}

	if (SetTokenNameTexts[Index])
	{
		if (SetTokenEntries.Num() == 1)
		{
			SetTokenNameTexts[Index]->SetText(SetTokenEntries[0].DisplayName);
			SetTokenNameTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			FString Summary;
			for (int32 EntryIndex = 0; EntryIndex < SetTokenEntries.Num(); ++EntryIndex)
			{
				if (EntryIndex > 0)
				{
					Summary += TEXT(" / ");
				}

				Summary += FText::Format(
					FText::FromString(TEXT("{0} {1}")),
					SetTokenEntries[EntryIndex].DisplayName,
					MakeRewardChoiceSignedCountText(SetTokenEntries[EntryIndex].Count)).ToString();
			}
			SetTokenNameTexts[Index]->SetText(FText::FromString(Summary));
			SetTokenNameTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}

		SetTokenNameTexts[Index]->SetColorAndOpacity(FSlateColor(SetTokenColor));
	}

	if (SetTokenIconImages[Index])
	{
		if (SetTokenEntries.Num() == 1)
		{
			if (UTexture2D* LoadedTokenIcon = SetTokenEntries[0].Icon.LoadSynchronous())
			{
				SetTokenIconImages[Index]->SetBrushFromTexture(LoadedTokenIcon, true);
				SetTokenIconImages[Index]->SetColorAndOpacity(SetTokenColor);
				SetTokenIconImages[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else
			{
				SetTokenIconImages[Index]->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		else
		{
			SetTokenIconImages[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (SetTokenCountTexts[Index])
	{
		if (SetTokenEntries.Num() == 1)
		{
			SetTokenCountTexts[Index]->SetText(SetTokenProgressTexts[Index]
				? MakeRewardChoiceSignedCountText(SetTokenEntries[0].Count)
				: MakeRewardChoiceCompactCountText(SetTokenEntries[0].Count, EffectProgressText));
			SetTokenCountTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			SetTokenCountTexts[Index]->SetText(!SetTokenProgressTexts[Index] && bHasEffectProgress
				? EffectProgressText
				: FText::GetEmpty());
			SetTokenCountTexts[Index]->SetVisibility(!SetTokenProgressTexts[Index] && bHasEffectProgress
				? ESlateVisibility::SelfHitTestInvisible
				: ESlateVisibility::Collapsed);
		}

		SetTokenCountTexts[Index]->SetColorAndOpacity(FSlateColor(SetTokenColor));
	}

	if (SetTokenProgressTexts[Index])
	{
		if (bHasEffectProgress)
		{
			SetTokenProgressTexts[Index]->SetText(EffectProgressText);
			SetTokenProgressTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			SetTokenProgressTexts[Index]->SetText(FText::GetEmpty());
			SetTokenProgressTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}

		SetTokenProgressTexts[Index]->SetColorAndOpacity(FSlateColor(SetTokenColor));
	}

	if (SetTokenUnlockTexts[Index])
	{
		const FText UnlockText = MakeRewardChoiceSetTokenUnlockText(SetTokenEntries);
		if (!UnlockText.IsEmpty())
		{
			SetTokenUnlockTexts[Index]->SetText(UnlockText);
			SetTokenUnlockTexts[Index]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			SetTokenUnlockTexts[Index]->SetText(FText::GetEmpty());
			SetTokenUnlockTexts[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}

		SetTokenUnlockTexts[Index]->SetColorAndOpacity(FSlateColor(SetTokenColor));
	}
}

void UMA_RewardChoiceWidget::HandleChoiceClicked(int32 Index)
{
	if (bSelectionLocked || AnimationState == ERewardChoiceAnimationState::Exit)
	{
		return;
	}

	if (Choices.IsValidIndex(Index) && Choices[Index].Reward.IsValid())
	{
		PlayExitAnimation(Index);
	}
}

void UMA_RewardChoiceWidget::HandleChoice0Clicked()
{
	HandleChoiceClicked(0);
}

void UMA_RewardChoiceWidget::HandleChoice1Clicked()
{
	HandleChoiceClicked(1);
}

void UMA_RewardChoiceWidget::HandleChoice2Clicked()
{
	HandleChoiceClicked(2);
}

void UMA_RewardChoiceWidget::CacheBaseRenderTransformsIfNeeded()
{
	if (bHasCachedBaseRenderTransforms)
	{
		return;
	}

	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	BaseRootScale = GetRenderTransform().Scale;
	BaseRootTranslation = GetRenderTransform().Translation;

	if (BackgroundImage)
	{
		BackgroundImage->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		BaseBackgroundScale = BackgroundImage->GetRenderTransform().Scale;
		BaseBackgroundTranslation = BackgroundImage->GetRenderTransform().Translation;
	}

	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (UButton* Button = GetChoiceButton(Index))
		{
			Button->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			BaseChoiceScales[Index] = Button->GetRenderTransform().Scale;
			BaseChoiceTranslations[Index] = Button->GetRenderTransform().Translation;
		}
	}

	bHasCachedBaseRenderTransforms = true;
}

void UMA_RewardChoiceWidget::PlayIntroAnimation()
{
	CacheBaseRenderTransformsIfNeeded();
	PendingChoiceIndex = INDEX_NONE;
	bSelectionLocked = false;
	SetChoiceButtonsEnabled(true);

	if (!bEnableIntroAnimation)
	{
		AnimationState = ERewardChoiceAnimationState::None;
		ApplyWidgetVisual(this, BaseRootScale, BaseRootTranslation, 1.f, 1.f, FVector2D::ZeroVector);
		ApplyWidgetVisual(BackgroundImage.Get(), BaseBackgroundScale, BaseBackgroundTranslation, 1.f, 1.f, FVector2D::ZeroVector);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			ApplyWidgetVisual(GetChoiceButton(Index), BaseChoiceScales[Index], BaseChoiceTranslations[Index],
				1.f, 1.f, FVector2D::ZeroVector);
		}
		return;
	}

	IntroElapsedTime = 0.f;
	ExitElapsedTime = 0.f;
	AnimationState = ERewardChoiceAnimationState::Intro;

	ApplyWidgetVisual(this, BaseRootScale, BaseRootTranslation, 0.f, IntroStartScale, FVector2D(0.f, IntroOffsetY));
	ApplyWidgetVisual(BackgroundImage.Get(), BaseBackgroundScale, BaseBackgroundTranslation, 0.f,
		BackgroundIntroStartScale, FVector2D::ZeroVector);

	for (int32 Index = 0; Index < 3; ++Index)
	{
		ApplyWidgetVisual(GetChoiceButton(Index), BaseChoiceScales[Index], BaseChoiceTranslations[Index],
			0.f, IntroButtonStartScale, FVector2D(0.f, IntroButtonOffsetY));
	}
}

void UMA_RewardChoiceWidget::PlayExitAnimation(int32 SelectedIndex)
{
	CacheBaseRenderTransformsIfNeeded();
	PendingChoiceIndex = SelectedIndex;
	bSelectionLocked = true;
	SetChoiceButtonsEnabled(false);

	IntroElapsedTime = 0.f;
	ExitElapsedTime = 0.f;
	AnimationState = ERewardChoiceAnimationState::Exit;
}

void UMA_RewardChoiceWidget::ApplyIntroAnimation(float InDeltaTime)
{
	IntroElapsedTime += InDeltaTime;

	const float RootProgress = IntroDuration > 0.f ? FMath::Clamp(IntroElapsedTime / IntroDuration, 0.f, 1.f) : 1.f;
	const float RootEase = SmoothStep01(RootProgress);
	const float RootScale = ResolveSquishyScale(RootProgress, IntroStartScale, IntroOvershootScale);
	ApplyWidgetVisual(this, BaseRootScale, BaseRootTranslation, RootEase, RootScale,
		FVector2D(0.f, IntroOffsetY * (1.f - RootEase)));

	const float BackgroundProgress = FMath::Clamp(RootProgress / 0.82f, 0.f, 1.f);
	const float BackgroundEase = SmoothStep01(BackgroundProgress);
	const float BackgroundScale = ResolveSquishyScale(BackgroundProgress, BackgroundIntroStartScale, BackgroundIntroOvershootScale);
	ApplyWidgetVisual(BackgroundImage.Get(), BaseBackgroundScale, BaseBackgroundTranslation, BackgroundEase,
		BackgroundScale, FVector2D::ZeroVector);

	bool bAllButtonsFinished = true;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UButton* Button = GetChoiceButton(Index);
		if (!Button || !Choices.IsValidIndex(Index) || !Choices[Index].Reward.IsValid())
		{
			continue;
		}

		const float ButtonElapsed = IntroElapsedTime - static_cast<float>(Index) * IntroButtonStagger;
		const float ButtonProgress = IntroButtonDuration > 0.f ? FMath::Clamp(ButtonElapsed / IntroButtonDuration, 0.f, 1.f) : 1.f;
		const float ButtonEase = SmoothStep01(ButtonProgress);
		const float ButtonScale = ResolveSquishyScale(ButtonProgress, IntroButtonStartScale, IntroButtonOvershootScale);
		ApplyWidgetVisual(Button, BaseChoiceScales[Index], BaseChoiceTranslations[Index], ButtonEase, ButtonScale,
			FVector2D(0.f, IntroButtonOffsetY * (1.f - ButtonEase)));

		bAllButtonsFinished = bAllButtonsFinished && ButtonProgress >= 1.f;
	}

	if (RootProgress >= 1.f && bAllButtonsFinished)
	{
		AnimationState = ERewardChoiceAnimationState::None;
		ApplyWidgetVisual(this, BaseRootScale, BaseRootTranslation, 1.f, 1.f, FVector2D::ZeroVector);
		ApplyWidgetVisual(BackgroundImage.Get(), BaseBackgroundScale, BaseBackgroundTranslation, 1.f, 1.f, FVector2D::ZeroVector);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			ApplyWidgetVisual(GetChoiceButton(Index), BaseChoiceScales[Index], BaseChoiceTranslations[Index],
				1.f, 1.f, FVector2D::ZeroVector);
		}
	}
}

void UMA_RewardChoiceWidget::ApplyExitAnimation(float InDeltaTime)
{
	ExitElapsedTime += InDeltaTime;

	const float Progress = ExitDuration > 0.f ? FMath::Clamp(ExitElapsedTime / ExitDuration, 0.f, 1.f) : 1.f;
	const float Ease = SmoothStep01(Progress);
	const float SharedOpacity = 1.f - SmoothStep01(FMath::Clamp((Progress - 0.18f) / 0.82f, 0.f, 1.f));
	const float RootScale = ResolveExitSelectedScale(Progress, 1.018f, 0.96f);
	ApplyWidgetVisual(this, BaseRootScale, BaseRootTranslation, SharedOpacity, RootScale,
		FVector2D(0.f, ExitOffsetY * Ease));

	const float BackgroundScale = FMath::Lerp(1.f, ExitBackgroundEndScale, Ease);
	ApplyWidgetVisual(BackgroundImage.Get(), BaseBackgroundScale, BaseBackgroundTranslation, SharedOpacity,
		BackgroundScale, FVector2D::ZeroVector);

	for (int32 Index = 0; Index < 3; ++Index)
	{
		UButton* Button = GetChoiceButton(Index);
		if (!Button || !Choices.IsValidIndex(Index) || !Choices[Index].Reward.IsValid())
		{
			continue;
		}

		const bool bSelected = Index == PendingChoiceIndex;
		const float ButtonScale = bSelected
			? ResolveExitSelectedScale(Progress, ExitSelectedPulseScale, ExitSelectedEndScale)
			: FMath::Lerp(1.f, ExitUnselectedEndScale, Ease);
		const float ButtonOpacity = SharedOpacity;
		ApplyWidgetVisual(Button, BaseChoiceScales[Index], BaseChoiceTranslations[Index], ButtonOpacity, ButtonScale,
			FVector2D::ZeroVector);
	}

	if (Progress >= 1.f)
	{
		FinishExitAnimation();
	}
}

void UMA_RewardChoiceWidget::FinishExitAnimation()
{
	AnimationState = ERewardChoiceAnimationState::None;

	const int32 ChoiceIndex = PendingChoiceIndex;
	PendingChoiceIndex = INDEX_NONE;

	if (Choices.IsValidIndex(ChoiceIndex) && Choices[ChoiceIndex].Reward.IsValid())
	{
		OnRewardChoiceSelected.Broadcast(ChoiceIndex);
	}

	if (IsInViewport())
	{
		// Reward grant failures leave the widget alive. Restore it instead of keeping an invisible locked UI.
		PlayIntroAnimation();
	}
}

void UMA_RewardChoiceWidget::SetChoiceButtonsEnabled(bool bEnabled)
{
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (UButton* Button = GetChoiceButton(Index))
		{
			const bool bHasChoice = Choices.IsValidIndex(Index) && Choices[Index].Reward.IsValid();
			Button->SetIsEnabled(bEnabled && bHasChoice);
		}
	}
}

void UMA_RewardChoiceWidget::ApplyWidgetVisual(UWidget* Widget, const FVector2D& BaseScale,
	const FVector2D& BaseTranslation, float Opacity, float ScaleMultiplier, const FVector2D& TranslationOffset) const
{
	if (!Widget)
	{
		return;
	}

	Widget->SetRenderOpacity(Opacity);
	Widget->SetRenderScale(BaseScale * ScaleMultiplier);
	Widget->SetRenderTranslation(BaseTranslation + TranslationOffset);
}

UButton* UMA_RewardChoiceWidget::GetChoiceButton(int32 Index) const
{
	switch (Index)
	{
	case 0:
		return ChoiceButton0.Get();
	case 1:
		return ChoiceButton1.Get();
	case 2:
		return ChoiceButton2.Get();
	default:
		return nullptr;
	}
}
