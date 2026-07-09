#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Contents/MA_RewardChoiceTypes.h"
#include "GameplayTagContainer.h"
#include "MA_RewardChoiceWidget.generated.h"

class AMA_CharacterBase;
class UBorder;
class UButton;
class UImage;
class UMA_ElementVisualData;
class UMA_RarityColorData;
class UMA_RewardTokenPayloadDataAsset;
class UMA_SetEffectDataAsset;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardChoiceSelected, int32, ChoiceIndex);

UCLASS()
class MOCHIADVANTURE_API UMA_RewardChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void InitializeRewardChoices(
		AMA_CharacterBase* InPlayer,
		const TArray<FMA_RewardChoiceEntry>& InChoices);

	UFUNCTION(BlueprintCallable, Category = "Reward")
	const TArray<FMA_RewardChoiceEntry>& GetChoices() const { return Choices; }

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnRewardChoiceSelected OnRewardChoiceSelected;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Reward")
	void OnChoicesUpdated(const TArray<FMA_RewardChoiceEntry>& UpdatedChoices);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation")
	bool bEnableIntroAnimation = true;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroDuration = 0.42f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.0"))
	float IntroButtonStagger = 0.055f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroButtonDuration = 0.32f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation")
	float IntroOffsetY = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation")
	float IntroButtonOffsetY = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroStartScale = 0.88f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroOvershootScale = 1.035f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroButtonStartScale = 0.78f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float IntroButtonOvershootScale = 1.085f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float BackgroundIntroStartScale = 0.94f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float BackgroundIntroOvershootScale = 1.025f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float ExitDuration = 0.34f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation")
	float ExitOffsetY = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float ExitSelectedPulseScale = 1.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float ExitSelectedEndScale = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float ExitUnselectedEndScale = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Animation", meta = (ClampMin = "0.01"))
	float ExitBackgroundEndScale = 0.96f;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RewardTypeText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RewardTypeText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RewardTypeText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FlavorText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FlavorText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FlavorText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SetTokenPanel0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SetTokenPanel1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SetTokenPanel2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenNameText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenNameText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenNameText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenCountText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenCountText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenCountText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenProgressText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenProgressText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenProgressText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenUnlockText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenUnlockText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SetTokenUnlockText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SetTokenIconImage0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SetTokenIconImage1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SetTokenIconImage2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SetTokenBorder0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SetTokenBorder1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SetTokenBorder2;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Set Token")
	TMap<FGameplayTag, FLinearColor> SetTokenColors;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Set Token")
	FLinearColor DefaultSetTokenColor = FLinearColor(0.8f, 0.8f, 0.8f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Set Token")
	FLinearColor MultipleSetTokenColor = FLinearColor(0.9f, 0.85f, 0.55f, 1.f);

private:
	enum class ERewardChoiceAnimationState : uint8
	{
		None,
		Intro,
		Exit
	};

	void BindChoiceButtons();
	void CacheRewardDisplayData();
	void RefreshChoiceDisplays();
	void RefreshChoiceDisplay(int32 Index);
	void HandleChoiceClicked(int32 Index);
	void CacheBaseRenderTransformsIfNeeded();
	void PlayIntroAnimation();
	void PlayExitAnimation(int32 SelectedIndex);
	void ApplyIntroAnimation(float InDeltaTime);
	void ApplyExitAnimation(float InDeltaTime);
	void FinishExitAnimation();
	void SetChoiceButtonsEnabled(bool bEnabled);
	void ApplyWidgetVisual(UWidget* Widget, const FVector2D& BaseScale, const FVector2D& BaseTranslation,
		float Opacity, float ScaleMultiplier, const FVector2D& TranslationOffset) const;
	UButton* GetChoiceButton(int32 Index) const;

	UFUNCTION()
	void HandleChoice0Clicked();

	UFUNCTION()
	void HandleChoice1Clicked();

	UFUNCTION()
	void HandleChoice2Clicked();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> Player;

	UPROPERTY()
	TArray<FMA_RewardChoiceEntry> Choices;

	UPROPERTY()
	TObjectPtr<UMA_RewardTokenPayloadDataAsset> CachedTokenPayloadData;

	UPROPERTY()
	TObjectPtr<UMA_ElementVisualData> CachedElementVisualData;

	UPROPERTY()
	TObjectPtr<UMA_RarityColorData> CachedRarityColorData;

	UPROPERTY()
	TObjectPtr<UMA_SetEffectDataAsset> CachedSetEffectData;

	FVector2D BaseRootScale = FVector2D(1.f, 1.f);
	FVector2D BaseRootTranslation = FVector2D::ZeroVector;
	FVector2D BaseBackgroundScale = FVector2D(1.f, 1.f);
	FVector2D BaseBackgroundTranslation = FVector2D::ZeroVector;
	FVector2D BaseChoiceScales[3] = { FVector2D(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(1.f, 1.f) };
	FVector2D BaseChoiceTranslations[3] = { FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector };
	ERewardChoiceAnimationState AnimationState = ERewardChoiceAnimationState::None;
	float IntroElapsedTime = 0.f;
	float ExitElapsedTime = 0.f;
	int32 PendingChoiceIndex = INDEX_NONE;
	bool bHasCachedBaseRenderTransforms = false;
	bool bSelectionLocked = false;
	bool bConstructed = false;
};
