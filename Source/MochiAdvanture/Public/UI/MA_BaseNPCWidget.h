#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_BaseNPC.h"
#include "Blueprint/UserWidget.h"
#include "MA_BaseNPCWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UMA_RunSubsystem;

UCLASS(Abstract)
class MOCHIADVANTURE_API UMA_BaseNPCWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** NPC가 AddToViewport 전에 호출. NPC 레퍼런스 저장. */
	void InitializeWidget(AMA_BaseNPC* InNPC);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** NativeConstruct에서 RunSubsystem 준비 후 호출. 서브클래스에서 초기 표시 갱신에 사용. */
	virtual void OnInitialized() {}

	/** Soul 수량 변경 시 SoulCountText 갱신 후 호출. 서브클래스에서 버튼 상태 등 추가 처리. */
	virtual void OnSoulCountChanged(int32 NewSoulCount) {}

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NPCNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NPCDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCPortraitImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceDescriptionText0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceDescriptionText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceDescriptionText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceDescriptionText3;

	UPROPERTY()
	TObjectPtr<AMA_BaseNPC> OwnerNPC;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;

private:
	UFUNCTION()
	void OnCloseClicked();

	UFUNCTION()
	void OnChoice0Clicked();

	UFUNCTION()
	void OnChoice1Clicked();

	UFUNCTION()
	void OnChoice2Clicked();

	UFUNCTION()
	void OnChoice3Clicked();

	UFUNCTION()
	void HandleSoulCountChanged(int32 NewSoulCount);

	void CacheChoiceWidgets();
	void BindChoiceButtons();
	void UnbindChoiceButtons();
	void RefreshNPCDisplay();
	void HandleChoiceClicked(int32 ChoiceIndex);

	UPROPERTY()
	TArray<TObjectPtr<UButton>> ChoiceButtons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ChoiceTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ChoiceDescriptionTexts;

	UPROPERTY()
	TArray<FMA_NPCChoice> ActiveChoices;
};
