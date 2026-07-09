#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "GameplayTagContainer.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Run/MA_LevelUpStatDataAsset.h"
#include "MA_RunOverviewWidget.generated.h"

class AMA_RoomRewardActor;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UImage;
class UPanelWidget;
class UWrapBox;
class AMA_PlayerStateBase;
class UMA_RunRewardDetailsWidget;
class UMA_RunOverviewWidget;
class UMA_RunMapWidget;
class UMA_RunSubsystem;
class UMA_AutoImageButtonWidget;
class UWidget;
class UMA_LevelUpStatEntryWidget;

UENUM(BlueprintType)
enum class EMA_RunOverviewTab : uint8
{
	Set,
	Stats,
	Items,
	Map
};

USTRUCT()
struct MOCHIADVANTURE_API FMA_RunOverviewTokenEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag TokenTag;

	UPROPERTY()
	int32 TotalCount = 0;

	UPROPERTY()
	FText DisplayName;

	UPROPERTY()
	FText Description;

	UPROPERTY()
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY()
	int32 DisplayPriority = 0;
};

USTRUCT()
struct MOCHIADVANTURE_API FMA_RunOverviewItemEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FMA_RewardItemInfo RewardInfo;

	UPROPERTY()
	int32 CollectedIndex = INDEX_NONE;
};

/**
 * Run overview UI root.
 * 이번 런의 Set/Stat/Item/Map 정보를 탭 단위로 표시한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_RunOverviewWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void RefreshRunOverview();

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectRewardByIndex(int32 RewardIndex);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectTokenByIndex(int32 TokenIndex);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectSetTokenByIndex(int32 TokenIndex);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectSetEffectByIndex(int32 SetEffectIndex);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectItemByIndex(int32 ItemIndex);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void SelectOverviewTab(EMA_RunOverviewTab NewTab);

	UFUNCTION(BlueprintCallable, Category = "Run Overview")
	virtual void CloseRunOverview();

	UFUNCTION(BlueprintCallable, Category = "Run Overview|Level Up Stat")
	bool UpgradeLevelUpStat(FGameplayTag StatTag);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> SetTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> StatsTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> ItemsTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> MapTabButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SetTabPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StatsTabPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ItemsTabPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MapTabPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> RewardIconBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> SetTokenBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> SetEffectBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> ItemBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_RunRewardDetailsWidget> RewardDetailsWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_RunRewardDetailsWidget> ItemDetailsWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyRewardText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptySetEffectText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyItemText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_RunMapWidget> MapWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> LevelUpStatBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelUpStatPointText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DepthText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomsClearedText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RewardCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamagePreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamageMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamageFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamageFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AttackSpeedPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AttackSpeedMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AttackSpeedFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AttackSpeedFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DodgeCooldownPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DodgeCooldownMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DodgeCooldownFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DodgeCooldownFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkillCooldownPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkillCooldownMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkillCooldownFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkillCooldownFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileSpeedPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileSpeedMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileSpeedFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileSpeedFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RangePreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RangeMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RangeFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RangeFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileCountPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileCountMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileCountFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileCountFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpreadAnglePreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpreadAngleMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpreadAngleFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpreadAngleFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxSpeedPreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxSpeedMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxSpeedFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxSpeedFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileScalePreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileScaleMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileScaleFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProjectileScaleFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PiercePreClampText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PierceMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PierceFinalMultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PierceFinalText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview")
	FVector2D TokenButtonSize = FVector2D(180.f, 40.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Overview|Level Up Stat")
	TSubclassOf<UMA_LevelUpStatEntryWidget> LevelUpStatEntryWidgetClass;

	void RefreshLevelUpStatPointText() const;
	void RebuildLevelUpStatEntryList();

private:
	void CacheCollectedTokenEntries();
	void CacheSetOverviewEntries();
	void CacheCollectedItemEntries();
	void RefreshSummaryTexts() const;
	void RefreshStatTexts() const;
	void RefreshMapPreview();
	void RefreshTabVisibility();
	void RebuildTokenButtonList();
	void RebuildSetTokenButtonList();
	void RebuildSetEffectButtonList();
	void RebuildItemButtonList();
	void AddTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex);
	void AddSetTokenButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 TokenIndex);
	void AddSetEffectButton(const FMA_RunOverviewTokenEntry& TokenEntry, int32 SetEffectIndex);
	void AddItemButton(const FMA_RunOverviewItemEntry& ItemEntry, int32 ItemIndex);
	FMA_RewardItemInfo MakeRewardInfoFromTokenEntry(const FMA_RunOverviewTokenEntry& TokenEntry) const;
	UMA_RunSubsystem* GetRunSubsystem() const;
	AMA_PlayerStateBase* GetOwningMAPlayerState() const;

	UFUNCTION()
	void HandleCloseButtonClicked();

	UFUNCTION()
	void HandleSetTabButtonClicked();

	UFUNCTION()
	void HandleStatsTabButtonClicked();

	UFUNCTION()
	void HandleItemsTabButtonClicked();

	UFUNCTION()
	void HandleMapTabButtonClicked();

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewTokenEntry> CachedTokenEntries;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewTokenEntry> CachedSetTokenEntries;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewTokenEntry> CachedSetEffectEntries;

	UPROPERTY(Transient)
	TArray<FMA_RunOverviewItemEntry> CachedItemEntries;

	EMA_RunOverviewTab ActiveTab = EMA_RunOverviewTab::Stats;
};

UCLASS()
class MOCHIADVANTURE_API UMA_LevelUpStatEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Level Up Stat")
	void InitializeLevelUpStatEntry(UMA_RunOverviewWidget* InOwnerWidget, const FMA_LevelUpStatEntry& InEntry);

	UFUNCTION(BlueprintCallable, Category = "Level Up Stat")
	void RefreshLevelUpStatEntry();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Level Up Stat")
	FORCEINLINE FGameplayTag GetStatTag() const { return Entry.StatTag; }

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DisplayNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RankText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> UpgradeButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Level Up Stat")
	TObjectPtr<UMA_RunOverviewWidget> OwnerWidget;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Level Up Stat")
	FMA_LevelUpStatEntry Entry;

private:
	UFUNCTION()
	void HandleUpgradeButtonClicked();
};

UENUM()
enum class EMA_RunOverviewButtonEntryType : uint8
{
	Token,
	SetToken,
	SetEffect,
	Item
};

UCLASS()
class MOCHIADVANTURE_API UMA_RunRewardIconButton : public UButton
{
	GENERATED_BODY()

public:
	void InitializeRewardButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InRewardIndex);
	void InitializeTokenButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InTokenIndex);
	void InitializeSetTokenButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InTokenIndex);
	void InitializeSetEffectButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InSetEffectIndex);
	void InitializeItemButton(UMA_RunOverviewWidget* InOwnerWidget, int32 InItemIndex);

private:
	UFUNCTION()
	void HandleClicked();

	UPROPERTY()
	TObjectPtr<UMA_RunOverviewWidget> OwnerWidget;

	EMA_RunOverviewButtonEntryType EntryType = EMA_RunOverviewButtonEntryType::Token;
	int32 EntryIndex = INDEX_NONE;
};
