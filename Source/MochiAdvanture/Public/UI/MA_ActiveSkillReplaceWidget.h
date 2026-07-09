#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_ActiveSkillReplaceWidget.generated.h"

class AMA_CharacterBase;
class UImage;
class UMA_ActiveSkill;
class UMA_AutoImageButtonWidget;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMAActiveSkillReplaceSlotSelected, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMAActiveSkillReplaceDeclined);

UCLASS()
class MOCHIADVANTURE_API UMA_ActiveSkillReplaceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "ActiveSkill|Replace")
	void InitializeReplacement(
		AMA_CharacterBase* InPlayer,
		TSubclassOf<UMA_ActiveSkill> InNewSkillClass,
		const FMA_RewardItemInfo& InNewSkillInfo);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill|Replace")
	void SelectSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "ActiveSkill|Replace")
	void DeclineReplacement();

	UPROPERTY(BlueprintAssignable, Category = "ActiveSkill|Replace")
	FMAActiveSkillReplaceSlotSelected OnReplaceSlotSelected;

	UPROPERTY(BlueprintAssignable, Category = "ActiveSkill|Replace")
	FMAActiveSkillReplaceDeclined OnReplaceDeclined;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> ReplaceSlotButton0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> ReplaceSlotButton1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMA_AutoImageButtonWidget> DeclineButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NewSkillNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NewSkillDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NewSkillIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Slot1NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Slot2NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Slot1IconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Slot2IconImage;

private:
	UFUNCTION()
	void HandleReplaceSlot0Clicked();

	UFUNCTION()
	void HandleReplaceSlot1Clicked();

	UFUNCTION()
	void HandleDeclineClicked();

	void BindButtons();
	void RefreshDisplay();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> Player;

	UPROPERTY()
	TSubclassOf<UMA_ActiveSkill> NewSkillClass;

	UPROPERTY()
	FMA_RewardItemInfo NewSkillInfo;
};
