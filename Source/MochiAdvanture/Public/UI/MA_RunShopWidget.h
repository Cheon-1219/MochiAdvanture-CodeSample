#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_RunShopWidget.generated.h"

class AMA_CharacterBase;
class AMA_RunShopNPC;
class UBorder;
class UButton;
class UImage;
class UTextBlock;
class UMA_RunSubsystem;

UCLASS()
class MOCHIADVANTURE_API UMA_RunShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void InitializeShop(AMA_RunShopNPC* InOwnerShop, AMA_CharacterBase* InPlayer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shop")
	void OnShopDisplayRefreshed();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ShopNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ShopDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OfferButton6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailedDescriptionText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoldOutText6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage6;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder4;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder5;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder6;

private:
	UFUNCTION()
	void OnCloseClicked();

	UFUNCTION()
	void OnOffer0Clicked();

	UFUNCTION()
	void OnOffer1Clicked();

	UFUNCTION()
	void OnOffer2Clicked();

	UFUNCTION()
	void OnOffer3Clicked();

	UFUNCTION()
	void OnOffer4Clicked();

	UFUNCTION()
	void OnOffer5Clicked();

	UFUNCTION()
	void OnOffer6Clicked();

	UFUNCTION()
	void HandleSoulCountChanged(int32 NewSoulCount);

	void CacheOfferWidgets();
	void BindButtons();
	void UnbindButtons();
	void RefreshShopDisplay();
	void RefreshOfferDisplay(int32 OfferIndex);
	void HandleOfferClicked(int32 OfferIndex);

	UPROPERTY()
	TObjectPtr<AMA_RunShopNPC> OwnerShop;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> Player;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> OfferButtons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ItemNameTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> DescriptionTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> DetailedDescriptionTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> RarityLabelTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CostTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SoldOutTexts;

	UPROPERTY()
	TArray<TObjectPtr<UImage>> ItemIconImages;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> RarityBorders;
};
