#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RunMapGenerationData.generated.h"

USTRUCT(BlueprintType)
struct FMA_RunMapRoomTypeWeight
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "에디터 배열에서 표시할 항목 제목입니다. 자동으로 갱신됩니다."))
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ToolTip = "이 가중치 항목이 선택할 방 타입입니다."))
	ERoomType RoomType = ERoomType::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ToolTip = "해당 방 타입이 선택될 상대 가중치입니다. 0이면 선택되지 않습니다."))
	float Weight = 1.0f;
};

USTRUCT(BlueprintType)
struct FMA_RunMapFloorRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "에디터 배열에서 표시할 층 규칙 제목입니다. 자동으로 갱신됩니다."))
	FString DisplayTitle;

	/** Floor inside the currently visible region map. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "현재 지역 지도 안에서의 층 번호입니다. 배열 인덱스와 자동으로 동기화됩니다. TotalFloors가 15이면 0~14를 사용합니다."))
	int32 FloorIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ToolTip = "켜면 이 층은 가중치 랜덤 대신 FixedRoomType 하나로 고정됩니다."))
	bool bUseFixedRoomType = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (EditCondition = "bUseFixedRoomType", ToolTip = "bUseFixedRoomType이 켜졌을 때 이 층에 강제로 배정할 방 타입입니다."))
	ERoomType FixedRoomType = ERoomType::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (TitleProperty = "DisplayTitle", EditCondition = "!bUseFixedRoomType", ToolTip = "이 층에서 사용할 방 타입별 랜덤 가중치입니다. bUseFixedRoomType이 꺼져 있을 때 사용됩니다."))
	TArray<FMA_RunMapRoomTypeWeight> RoomTypeWeights;
};

USTRUCT(BlueprintType)
struct FMA_RunMapRoomTypeDistributionRule
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "에디터 배열에서 표시할 항목 제목입니다. 자동으로 갱신됩니다."))
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ToolTip = "이 보정 규칙을 적용할 방 타입입니다."))
	ERoomType RoomType = ERoomType::Combat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ToolTip = "현재 지역 맵 전체 노드 기준의 소프트 최소 개수입니다. 실제 플레이어가 한 경로에서 만나는 개수가 아니라, 생성된 모든 선택지 노드 기준입니다. 0이면 최소 보정을 사용하지 않습니다."))
	int32 SoftMinCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ToolTip = "현재 지역 맵 전체 노드 기준의 소프트 최대 개수입니다. 0이면 최대 보정을 사용하지 않습니다. 최대에 도달하면 가중치를 OverMaxMultiplier만큼 낮추지만, 맵 생성 실패를 피해야 하면 fallback에서 완화될 수 있습니다."))
	int32 SoftMaxCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.0", ToolTip = "SoftMinCount보다 적게 배치된 타입의 기본 부스트 배율입니다. 남은 배치 가능 슬롯이 부족할수록 이 값보다 더 강하게 적용될 수 있습니다."))
	float UnderMinBoost = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ToolTip = "SoftMaxCount에 도달한 타입의 가중치에 곱할 배율입니다. 0에 가까울수록 최대 개수를 강하게 억제합니다."))
	float OverMaxMultiplier = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ToolTip = "같은 Floor에 이미 같은 타입이 배치되어 있을 때 곱할 배율입니다. 낮을수록 같은 층 중복을 강하게 줄입니다."))
	float SameFloorMultiplier = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ToolTip = "가까운 이전 Floor에 같은 타입이 있을 때 몰림을 줄일 범위입니다. 0이면 가까운 Floor 보정을 사용하지 않습니다."))
	int32 NearbyFloorRadius = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ToolTip = "NearbyFloorRadius 안의 이전 Floor에 같은 타입이 있을 때 곱할 배율입니다. 낮을수록 가까운 층에 몰리는 현상을 줄입니다."))
	float NearbyFloorMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0", ToolTip = "현재 노드로 들어오는 이전 노드 중 같은 타입이 있을 때 곱할 배율입니다. 낮을수록 실제 선택 경로에서 같은 타입이 연속되는 현상을 줄입니다."))
	float IncomingRepeatMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ToolTip = "이 타입이 마지막으로 나온 뒤 이 Floor 수 이상 지나면 StarvationBoost를 적용합니다. 0이면 오래 안 나온 타입 보정을 사용하지 않습니다."))
	int32 StarvationFloorGap = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.0", ToolTip = "StarvationFloorGap 조건을 만족했을 때 곱할 부스트 배율입니다."))
	float StarvationBoost = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ToolTip = "켜면 보스 직전 Floor의 이 타입은 SoftMin/SoftMax 개수 계산에서 제외합니다. 보스 직전 고정 Rest처럼 별도 보장 노드를 quota 밖으로 빼고 싶을 때 사용합니다."))
	bool bExcludePreBossFloorFromQuota = false;
};

UCLASS()
class MOCHIADVANTURE_API UMA_RunMapGenerationData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UMA_RunMapGenerationData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (ClampMin = "2", ToolTip = "한 지역 지도에 포함될 전체 층 수입니다. 15이면 Depth 0~14처럼 한 지역이 15개 층으로 구성됩니다."))
	int32 TotalFloors = 15;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (ClampMin = "1", ToolTip = "시작층(Floor 0)에 생성할 시작 노드 개수입니다. 여러 시작 경로를 만들 때 사용합니다."))
	int32 StartNodeCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (ClampMin = "1", ToolTip = "중간층에 생성할 최소 노드 개수입니다. 시작층과 보스층에는 적용되지 않습니다."))
	int32 MinNodesPerFloor = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (ClampMin = "1", ToolTip = "중간층에 생성할 최대 노드 개수입니다. 시작층과 보스층에는 적용되지 않습니다."))
	int32 MaxNodesPerFloor = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Links", meta = (ClampMin = "1", ClampMax = "3", ToolTip = "각 노드가 다음 층으로 연결할 최소 노드 수입니다. Slay the Spire식 경로라 1~3 범위를 권장합니다."))
	int32 MinOutgoingLinks = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Links", meta = (ClampMin = "1", ClampMax = "3", ToolTip = "각 노드가 다음 층으로 연결할 최대 노드 수입니다. 값이 클수록 선택지가 많아집니다."))
	int32 MaxOutgoingLinks = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Links", meta = (ClampMin = "0", ToolTip = "허용할 최대 연결선 교차 수입니다. 0이면 교차 없는 지도를 우선 생성하며, 실패가 잦으면 값을 조금 올리세요."))
	int32 MaxAllowedCrossings = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "1.0", ToolTip = "논리 지도 좌표의 전체 가로 폭입니다. 노드 X 배치의 기준 폭으로 사용됩니다."))
	float MapWidth = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "1.0", ToolTip = "층 사이의 Y축 간격입니다. 값이 클수록 아래에서 위로 더 넓게 펼쳐집니다."))
	float FloorYSpacing = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "1.0", ToolTip = "같은 층 노드 사이의 기본 X축 간격입니다."))
	float NodeXSpacing = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ToolTip = "노드 위치에 적용할 랜덤 오프셋 범위입니다. 너무 균일한 배치를 피하되, 값이 크면 겹침이나 선 교차가 늘 수 있습니다."))
	FVector2D NodeRandomOffset = FVector2D(70.f, 24.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0.0", ToolTip = "같은 층 노드 사이에 보장하려는 최소 X 거리입니다. 노드 겹침 방지에 사용됩니다."))
	float MinNodeDistance = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (ClampMin = "1", ToolTip = "맵 생성 검증에 실패했을 때 재시도할 최대 횟수입니다. 연결선 교차 제한이나 후보 방 부족이 빡빡하면 실패할 수 있습니다."))
	int32 MaxGenerationAttempts = 32;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (ToolTip = "첫 지역의 시작층 노드에 사용할 방 타입입니다. 일반적으로 Start를 사용합니다."))
	ERoomType FirstRegionStartRoomType = ERoomType::Start;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (ToolTip = "두 번째 지역부터 시작층 노드에 사용할 방 타입입니다. Depth 15에서 Haven으로 다시 시작하려면 Haven을 사용합니다."))
	ERoomType SubsequentRegionStartRoomType = ERoomType::Haven;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (ToolTip = "각 지역의 마지막 층에 고정으로 배정할 보스 방 타입입니다."))
	ERoomType BossRoomType = ERoomType::Boss;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (TitleProperty = "DisplayTitle", ToolTip = "층별 방 타입 규칙입니다. 시작층과 마지막 보스층은 별도 고정 규칙을 우선 적용합니다."))
	TArray<FMA_RunMapFloorRule> FloorRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Distribution", meta = (TitleProperty = "DisplayTitle", ToolTip = "RoomType별 최종 가중치 보정 규칙입니다. Depth/Floor별 기본 가중치를 유지한 채, 맵 전체 개수와 분산 상태에 따라 배율을 곱해 몰림과 누락을 줄입니다."))
	TArray<FMA_RunMapRoomTypeDistributionRule> RoomTypeDistributionRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (ClampMin = "1.0", ToolTip = "지도 UI에서 노드와 연결선 주위에 둘 여백입니다. 논리 좌표를 위젯 좌표로 옮길 때 더해집니다."))
	float CanvasPadding = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (ToolTip = "지도 노드 위젯 하나의 기본 크기입니다. RunMapWidget이 Canvas Slot 크기로 사용합니다."))
	FVector2D NodeWidgetSize = FVector2D(96.f, 96.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (ClampMin = "1.0", ToolTip = "지도 연결선을 그릴 때 사용할 선 두께입니다."))
	float LineThickness = 4.f;

	const FMA_RunMapFloorRule* FindRuleForFloor(int32 FloorIndex) const;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;
#endif
};
