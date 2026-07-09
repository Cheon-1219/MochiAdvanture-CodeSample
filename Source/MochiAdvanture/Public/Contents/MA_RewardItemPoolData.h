#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_RewardItemPoolData.generated.h"

class AMA_RoomRewardActor;

// ──────────────────────────────────────────────────────────────────
//  UMA_RewardItemPoolData
//
//  프로젝트 전체 보상 아이템 풀.
//  희귀도별로 아이템 클래스를 등록해두면 보상 선택 흐름이
//  RewardRarityWeightData에서 뽑은 희귀도에 맞는 아이템을 선택한다.
// ──────────────────────────────────────────────────────────────────

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RewardItemPoolData : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITORONLY_DATA
	/** 검색어. 클래스 이름의 일부를 입력하면 된다. 대소문자 무시. */
	UPROPERTY(EditAnywhere, Category = "Filter")
	FString SearchKeyword;

	/** SearchItem 실행 결과. 읽기 전용. */
	UPROPERTY(VisibleAnywhere, Category = "Filter")
	TArray<FString> SearchResults;
#endif

#if WITH_EDITOR
	/** ItemRarityMap을 Common → Rare → Epic → Legendary → Bind → None 순으로 정렬. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByRarity();

	/** ItemRarityMap을 Key 클래스 이름 오름차순으로 정렬. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByKeyName();

	/** 검색어를 포함하는 아이템 클래스 이름을 SearchResults에 채운다. */
	UFUNCTION(CallInEditor, Category = "Filter")
	void SearchItem();
#endif

	/** 보상 액터 클래스 → 희귀도. 아이템 등록 및 희귀도 지정을 한 곳에서 관리. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	TMap<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity> ItemRarityMap;
};
