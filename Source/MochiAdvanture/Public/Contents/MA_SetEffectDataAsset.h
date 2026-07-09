#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MA_SetEffectDataAsset.generated.h"

class UMA_BoostOverlayWidget;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_SetEffectTier
{
	GENERATED_BODY()

	/** 이 개수에 처음 도달했을 때 GrantedPayloadToken(Set.Tier.*)을 1회 적용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (ClampMin = "1"))
	int32 RequiredCount = 1;

	/** 티어 도달 시 RewardTokenPayloadData에서 찾아 적용할 Set.Tier 토큰. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (Categories = "Set.Tier", DisplayName = "Granted Tier Token"))
	FGameplayTag GrantedPayloadToken;

	/** Tier payload 적용 횟수. 보통 1로 둔다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (ClampMin = "1", DisplayName = "Granted Tier Count"))
	int32 GrantedPayloadCount = 1;

	/** 티어 도달 시 플레이어 위에 표시할 메시지. 비워두면 표시하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback")
	FText ActivationMessage;

	/** ActivationMessage 표시 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback")
	FLinearColor ActivationMessageColor = FLinearColor::White;

	/** 티어 도달 시 화면 테두리에 재생할 Boost Overlay 위젯. 비워두면 재생하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback")
	TSubclassOf<UMA_BoostOverlayWidget> BoostOverlayWidgetClass;

	/** Boost Overlay 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback")
	FLinearColor BoostOverlayColor = FLinearColor::White;

	/** Boost Overlay 강조 배율. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback", meta = (ClampMin = "0.1", ClampMax = "2.0"))
	float BoostOverlayIntensity = 1.f;

	/** Boost Overlay를 유지할 시간. 이후 HUD가 StopBoostOverlay를 호출해 자연스럽게 사라지게 한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect|Feedback", meta = (ClampMin = "0.05"))
	float BoostOverlayDuration = 0.55f;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_SetEffectDefinition
{
	GENERATED_BODY()

	/** 누적 기준이 되는 Reward Token 태그. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (Categories = "Set.Token"))
	FGameplayTag SetTokenTag;

	/** RequiredCount 도달 순서대로 열리는 세트 티어. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (TitleProperty = "GrantedPayloadToken"))
	TArray<FMA_SetEffectTier> Tiers;
};

/**
 * Reward Token 누적 개수에 따라 세트 티어 payload를 여는 데이터.
 *
 * 예: Set.Token.Flame 5개 도달 -> Set.Tier.Flame.First 1회 적용.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_SetEffectDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Set Effect", meta = (TitleProperty = "SetTokenTag"))
	TArray<FMA_SetEffectDefinition> SetEffects;
};
