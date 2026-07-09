#include "UI/MA_RewardInfoWidget.h"

#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Engine/Texture2D.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Contents/MA_RarityColorData.h"

void UMA_RewardInfoWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (SoulConvertButton)
	{
		SoulConvertButton->OnClicked.RemoveDynamic(this, &UMA_RewardInfoWidget::HandleSoulConvertClicked);
		SoulConvertButton->OnClicked.AddDynamic(this, &UMA_RewardInfoWidget::HandleSoulConvertClicked);
	}
}

void UMA_RewardInfoWidget::SetRewardInfo(const FMA_RewardItemInfo& Info)
{
	CachedInfo = Info;

	// ── 필수 텍스트 ───────────────────────────────────────────────
	ItemNameText->SetText(Info.ItemName);
	DescriptionText->SetText(Info.Description);

	// ── 아이콘 (소프트 레퍼런스 동기 로드) ───────────────────────
	if (ItemIconImage)
	{
		if (UTexture2D* LoadedIcon = Info.Icon.LoadSynchronous())
		{
			ItemIconImage->SetBrushFromTexture(LoadedIcon, true);
			ItemIconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			ItemIconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// ── 희귀도 색상 (Data Asset에서 조회) ────────────────────────
	FLinearColor RarityColor = FLinearColor::White;
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		if (UMA_RarityColorData* ColorData = Settings->RarityColorData.LoadSynchronous())
		{
			RarityColor = ColorData->GetColor(Info.Rarity);
		}
	}

	// ── 희귀도 텍스트 ─────────────────────────────────────────────
	if (RarityLabelText)
	{
		RarityLabelText->SetText(UEnum::GetDisplayValueAsText(Info.Rarity));
		RarityLabelText->SetColorAndOpacity(FSlateColor(RarityColor));
	}

	// ── 희귀도 테두리 색상 ────────────────────────────────────────
	if (RarityBorder)
	{
		RarityBorder->SetBrushColor(RarityColor);
	}

	// ── 플레이버 텍스트 ───────────────────────────────────────────
	if (FlavorText)
	{
		const bool bHasFlavor = !Info.FlavorText.IsEmpty();
		FlavorText->SetText(Info.FlavorText);
		FlavorText->SetVisibility(bHasFlavor
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	// ── 힌트는 SetReadyToCollect 에서 처리 ───────────────────────
	// (SetRewardInfo 후 SetReadyToCollect 호출 흐름을 따름)

	// SetRewardInfo 호출 시 Soul 비용 텍스트를 항상 초기화 (Shop 외 액터에서 잔상 방지)
	if (SoulCostText)
	{
		SoulCostText->SetVisibility(ESlateVisibility::Collapsed);
	}

	SetSoulConvertInfo(0, false);
}

void UMA_RewardInfoWidget::SetSoulCost(int32 Cost)
{
	if (!SoulCostText) return;

	if (Cost > 0)
	{
		SoulCostText->SetText(FText::Format(
			FText::FromString(TEXT("Soul: {0}")),
			FText::AsNumber(Cost)
		));
		SoulCostText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		SoulCostText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_RewardInfoWidget::SetReadyToCollect(bool bReady)
{
	// 수령 가능 힌트
	if (InteractHintText)
	{
		InteractHintText->SetText(CachedInfo.InteractHint);
		InteractHintText->SetVisibility(bReady
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	// "준비 중" 텍스트
	if (NotReadyText)
	{
		NotReadyText->SetVisibility(bReady
			? ESlateVisibility::Collapsed
			: ESlateVisibility::SelfHitTestInvisible);
	}
}

void UMA_RewardInfoWidget::SetSoulConvertInfo(int32 SoulAmount, bool bVisible)
{
	const bool bShowConvert = bVisible && SoulAmount > 0;
	if (SoulConvertText)
	{
		SoulConvertText->SetText(FText::Format(
			FText::FromString(TEXT("Convert: +{0} Soul")),
			FText::AsNumber(SoulAmount)));
		SoulConvertText->SetVisibility(bShowConvert
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (SoulConvertButton)
	{
		SoulConvertButton->SetIsEnabled(bShowConvert);
		SoulConvertButton->SetVisibility(bShowConvert
			? ESlateVisibility::Visible
			: ESlateVisibility::Collapsed);
	}
}

void UMA_RewardInfoWidget::HandleSoulConvertClicked()
{
	OnSoulConvertRequested.Broadcast();
}
