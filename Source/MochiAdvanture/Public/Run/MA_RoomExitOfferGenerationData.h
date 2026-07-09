#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RoomExitOfferGenerationData.generated.h"

USTRUCT(BlueprintType)
struct FMA_RoomExitOfferTypeRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "에디터 배열에서 표시할 규칙 제목입니다. RoomType과 조건을 기준으로 자동 갱신됩니다."))
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (ToolTip = "이 규칙이 출구 후보로 제안할 다음 방 타입입니다."))
	ERoomType RoomType = ERoomType::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (ClampMin = "0.0", ToolTip = "일반 랜덤 후보로 선택될 상대 가중치입니다. 0이면 최소 보장이나 고정 Depth 조건에서만 제안됩니다."))
	float Weight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (ToolTip = "켜면 이 방 타입 후보에 RewardThemeTokens 중 하나를 붙입니다. Combat/Elite처럼 토큰을 표시할 방에서 사용합니다."))
	bool bUseRewardThemeToken = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Region", meta = (ClampMin = "0", ToolTip = "현재 지역에서 이 방 타입을 최소 몇 번까지 우선 제안할지 정합니다. 실제 출구 후보로 표시될 때 카운트됩니다."))
	int32 MinOffersPerRegion = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Region", meta = (ClampMin = "0", ToolTip = "현재 지역에서 이 방 타입을 최대 몇 번까지 제안할지 정합니다. 0이면 지역 최대 제안을 제한하지 않습니다."))
	int32 MaxOffersPerRegion = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Run", meta = (ClampMin = "0", ToolTip = "이번 런 전체에서 이 방 타입을 최소 몇 번까지 우선 제안할지 정합니다. 실제 출구 후보로 표시될 때 카운트됩니다."))
	int32 MinOffersPerRun = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Run", meta = (ClampMin = "0", ToolTip = "이번 런 전체에서 이 방 타입을 최대 몇 번까지 제안할지 정합니다. 0이면 런 최대 제안을 제한하지 않습니다."))
	int32 MaxOffersPerRun = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Fixed", meta = (ToolTip = "비어 있지 않으면 지정한 절대 Depth에서만 이 방 타입이 후보로 제안됩니다. 제안되면 선택하지 않아도 카운트됩니다."))
	TArray<int32> FixedOfferDepths;
};

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RoomExitOfferGenerationData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UMA_RoomExitOfferGenerationData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ToolTip = "첫 지역을 시작할 때 직접 로드할 방 타입입니다. 일반적으로 Start 방을 지정합니다."))
	ERoomType FirstRegionStartRoomType = ERoomType::Start;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ToolTip = "두 번째 이후 지역을 시작할 때 직접 로드하거나 제안할 방 타입입니다. 한 지역만 사용할 때는 영향을 주지 않습니다."))
	ERoomType SubsequentRegionStartRoomType = ERoomType::Haven;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ToolTip = "지역 마지막에 강제로 제안할 보스 방 타입입니다."))
	ERoomType BossRoomType = ERoomType::Boss;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ClampMin = "2", ToolTip = "한 지역의 총 Depth 수입니다. 시작 방을 Depth 0으로 두면 기본값 15는 Depth 14에서 Boss를 제안합니다."))
	int32 RegionLength = 15;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progression", meta = (ClampMin = "-1", ToolTip = "지역 시작 Depth 기준 Boss가 나올 오프셋입니다. -1이면 RegionLength - 1을 사용합니다."))
	int32 BossDepthOffset = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (ClampMin = "1", ClampMax = "3", ToolTip = "방 클리어 후 표시할 출구 후보 개수입니다. 현재 RoomChoicePortal 수와 맞춰 사용하는 값입니다."))
	int32 ExitOfferCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (ClampMin = "1", ToolTip = "중복 금지와 방 풀 조건을 만족하는 출구 후보를 찾기 위해 시도할 최대 횟수입니다."))
	int32 MaxGenerationAttempts = 128;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer", meta = (TitleProperty = "DisplayTitle", ToolTip = "RoomType별 출구 후보 생성 규칙입니다. 최소/최대 제안 횟수, 고정 Depth, 토큰 표시 여부를 이곳에서 조정합니다."))
	TArray<FMA_RoomExitOfferTypeRule> RoomTypeRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Token", meta = (ToolTip = "Combat/Elite처럼 토큰을 표시하는 출구 후보에 붙일 보상 테마 토큰 목록입니다."))
	TArray<FGameplayTag> RewardThemeTokens;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer|Gem", meta = (ClampMin = "0", ToolTip = "Gem 방 전투를 클리어했을 때 지급할 고정 Gem 수량입니다."))
	int32 GemRewardAmount = 10;

	ERoomType GetRegionStartRoomType(int32 RegionIndex) const;
	int32 GetResolvedBossDepthOffset() const;
	int32 GetBossAbsoluteDepth(int32 RegionStartDepth) const;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
