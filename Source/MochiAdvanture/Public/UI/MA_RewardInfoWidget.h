#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_RewardInfoWidget.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class UButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMARewardInfoSoulConvertRequested);

// ──────────────────────────────────────────────────────────────────
//  UMA_RewardInfoWidget
//
//  플레이어가 InfoSphere에 진입하면 화면에 표시되는 보상 정보 UI.
//
//  [블루프린트 바인딩 규칙]
//  BindWidget  → 위젯 BP에 동일 이름의 위젯이 반드시 존재해야 함
//  BindWidgetOptional → 없어도 컴파일 에러 없음 (null 체크 후 사용)
//
//  필수 위젯 (BP에 반드시 포함):
//    - ItemNameText   : UTextBlock
//    - DescriptionText: UTextBlock
//
//  선택 위젯 (없으면 해당 영역 스킵):
//    - ItemIconImage  : UImage         아이콘 이미지
//    - RarityLabelText: UTextBlock     희귀도 텍스트
//    - RarityBorder   : UBorder        희귀도 색상 테두리
//    - FlavorText     : UTextBlock     아이템 플레이버 텍스트 (짧은 대사)
//    - InteractHintText: UTextBlock    "E 키로 수령" 힌트
// ──────────────────────────────────────────────────────────────────

UCLASS()
class MOCHIADVANTURE_API UMA_RewardInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	// 보상 정보를 위젯에 반영한다
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetRewardInfo(const FMA_RewardItemInfo& Info);

	// 수령 가능 여부에 따라 힌트 표시를 전환한다
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetReadyToCollect(bool bReady);

	// Soul 비용 표시. 0이면 숨김 (일반 보상에서는 호출하지 않으므로 자동으로 숨겨짐)
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetSoulCost(int32 Cost);

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetSoulConvertInfo(int32 SoulAmount, bool bVisible);

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FMARewardInfoSoulConvertRequested OnSoulConvertRequested;

protected:
	// ── 필수 바인딩 ─────────────────────────────────────────────
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	// ── 선택 바인딩 ─────────────────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RarityLabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RarityBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FlavorText;

	// bReadyToCollect == true 일 때 표시
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InteractHintText;

	// bReadyToCollect == false 일 때 표시 ("준비 중..." 등)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NotReadyText;

	// Soul 비용 표시 (Shop 슬롯 전용). SetRewardInfo 호출 시 자동으로 숨겨짐.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCostText;

	// 바닥에 놓인 ActiveSkill 보상을 Soul로 변환하는 버튼/텍스트.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SoulConvertButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulConvertText;

private:
	UFUNCTION()
	void HandleSoulConvertClicked();

	FMA_RewardItemInfo CachedInfo;
};
