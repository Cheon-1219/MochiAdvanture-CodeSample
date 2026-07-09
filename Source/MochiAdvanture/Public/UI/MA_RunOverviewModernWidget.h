#pragma once

#include "CoreMinimal.h"
#include "UI/MA_RunOverviewWidget.h"
#include "MA_RunOverviewModernWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UMA_RunSubsystem;
class AMA_PlayerStateBase;

/**
 * Cleaner replacement for the run overview screen.
 * 기존 PlayerController의 RunOverviewWidgetClass에 그대로 지정할 수 있도록
 * UMA_RunOverviewWidget을 상속한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_RunOverviewModernWidget : public UMA_RunOverviewWidget
{
	GENERATED_BODY()

public:
	virtual void RefreshRunOverview() override;
	virtual void SelectRewardByIndex(int32 RewardIndex) override;
	virtual void SelectTokenByIndex(int32 TokenIndex) override;
	virtual void SelectSetTokenByIndex(int32 TokenIndex) override;
	virtual void SelectSetEffectByIndex(int32 SetEffectIndex) override;
	virtual void SelectItemByIndex(int32 ItemIndex) override;
	virtual void SelectOverviewTab(EMA_RunOverviewTab NewTab) override;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Layout")
	FVector2D SetTokenSlotSize = FVector2D(116.f, 76.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Layout")
	FVector2D SetEffectSlotSize = FVector2D(260.f, 54.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Layout")
	FVector2D ItemSlotSize = FVector2D(76.f, 76.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Layout")
	FVector2D EntryIconSize = FVector2D(34.f, 34.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Style")
	FLinearColor EntryNormalColor = FLinearColor(0.055f, 0.062f, 0.070f, 0.86f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Style")
	FLinearColor EntrySelectedColor = FLinearColor(0.82f, 0.66f, 0.30f, 0.95f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Style")
	FLinearColor EntryInactiveColor = FLinearColor(0.04f, 0.045f, 0.05f, 0.52f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Style")
	FLinearColor EntryTextColor = FLinearColor(0.92f, 0.88f, 0.78f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Modern Style")
	FLinearColor EntryMutedTextColor = FLinearColor(0.58f, 0.58f, 0.56f, 1.f);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BuildItemCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCountText;

private:
	void CacheSetOverviewEntries();
	void CacheCollectedItemEntries();
	void RefreshStatTexts() const;
	void RefreshMapPreview();
	void RefreshTabVisibility();
	void RebuildSetTokenButtonList();
	void RebuildSetEffectButtonList();
	void RebuildItemButtonList();
	void AddSetTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex);
	void AddSetEffectButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 SetEffectIndex);
	void AddItemButton(const FMA_RunOverviewItemEntry& ItemEntry, int32 ItemIndex);
	void RefreshEntrySelectionVisuals();
	void ApplyButtonVisualState(UMA_RunRewardIconButton* Button, bool bSelected, bool bInactive) const;
	FMA_RewardItemInfo MakeRewardInfoFromTokenEntry(const FMA_RunOverviewTokenEntry& TokenEntry) const;
	UMA_RunRewardIconButton* CreateModernEntryButton(
		EMA_RunOverviewButtonEntryType EntryType,
		int32 EntryIndex,
		const FText& Title,
		const FText& Subtitle,
		const TSoftObjectPtr<UTexture2D>& Icon,
		const FVector2D& SlotSize,
		bool bInactive);
	UMA_RunSubsystem* GetRunSubsystem() const;
	AMA_PlayerStateBase* GetOwningMAPlayerState() const;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewTokenEntry> ModernSetTokenEntries;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewTokenEntry> ModernSetEffectEntries;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewItemEntry> ModernItemEntries;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMA_RunRewardIconButton>> SetTokenButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMA_RunRewardIconButton>> SetEffectButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMA_RunRewardIconButton>> ItemButtons;

	EMA_RunOverviewTab ModernActiveTab = EMA_RunOverviewTab::Stats;
	int32 SelectedSetTokenIndex = INDEX_NONE;
	int32 SelectedSetEffectIndex = INDEX_NONE;
	int32 SelectedItemIndex = INDEX_NONE;
};
