#pragma once

#include "CoreMinimal.h"
#include "UI/MA_BaseNPCWidget.h"
#include "MA_ShopWidget_Dep.generated.h"

class UButton;
class UTextBlock;
class AMA_ShopNPC_Dep;

// DEPRECATED: 이 클래스는 더 이상 사용되지 않습니다. 더미 데이터로만 보존됩니다.
// 새 상점 UI는 블루프린트 측에서 구현됩니다.
UCLASS(meta = (ToolTip = "[DEPRECATED] 사용 안 함. 더미 데이터 보존용."))
class MOCHIADVANTURE_API UMA_ShopWidget_Dep : public UMA_BaseNPCWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void OnInitialized() override;
	virtual void OnSoulCountChanged(int32 NewSoulCount) override;

	/** 제안된 아이템 구매 버튼. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BuyButton;

	/** 리롤 버튼. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RerollButton;

	/** 제안 아이템 이름 표시 (선택). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	/** 제안 아이템 구매 비용 표시 (선택). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCostText;

	/** 리롤 비용 표시 (선택). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RerollCostText;

private:
	UFUNCTION()
	void OnBuyClicked();

	UFUNCTION()
	void OnRerollClicked();

	void RefreshDisplay();
	void UpdateButtonStates(int32 CurrentSouls);

	UPROPERTY()
	TObjectPtr<AMA_ShopNPC_Dep> ShopNPC;
};
