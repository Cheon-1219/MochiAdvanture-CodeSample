#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_BaseNPC.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_ShopNPC_Dep.generated.h"

class AMA_RoomRewardActor;

// DEPRECATED: 이 클래스는 더 이상 사용되지 않습니다. 더미 데이터로만 보존됩니다.
// 새 상점 시스템은 블루프린트 측에서 구현됩니다.
UCLASS(meta = (ToolTip = "[DEPRECATED] 사용 안 함. 더미 데이터 보존용."))
class MOCHIADVANTURE_API AMA_ShopNPC_Dep : public AMA_BaseNPC
{
	GENERATED_BODY()

public:
	AMA_ShopNPC_Dep();

	/** 방문 시작 시 호출. 리롤 비용 초기화 + 첫 제안 생성. */
	void InitForNewVisit();

	/** 현재 제안된 아이템 구매. Soul 소비 + 월드 스폰. 성공 시 true. */
	bool TryPurchaseCurrentOffer();

	/** 리롤: Soul 소비 + 비용 2배 + 새 제안 생성. 소울 부족 시 false. */
	bool TryReroll();

	UFUNCTION(BlueprintPure, Category = "Shop")
	FText GetCurrentOfferName() const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetCurrentOfferCost() const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetCurrentRerollCost() const { return CurrentRerollCost; }

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool HasValidOffer() const;

protected:
	/** 등급별 등장 가중치. 0이면 해당 등급은 제안되지 않음. */
	UPROPERTY(EditDefaultsOnly, Category = "NPC|Offer", meta = (ToolTip = "[DEPRECATED] 기존 상점 NPC용 등장 가중치입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TMap<EMA_RewardRarity, float> RarityWeights;

	/** 등급별 구매 비용. */
	UPROPERTY(EditDefaultsOnly, Category = "NPC|Cost", meta = (ToolTip = "[DEPRECATED] 기존 상점 NPC용 등급별 비용입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TMap<EMA_RewardRarity, int32> RarityCosts;

	/** 첫 리롤 비용. 이후 누를 때마다 2배 증가. */
	UPROPERTY(EditDefaultsOnly, Category = "NPC|Reroll", meta = (ClampMin = "1", ToolTip = "[DEPRECATED] 기존 상점 NPC용 리롤 비용입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	int32 BaseRerollCost = 5;

private:
	void GenerateOffer();

	TSoftClassPtr<AMA_RoomRewardActor> CurrentOfferClass;
	EMA_RewardRarity CurrentOfferRarity = EMA_RewardRarity::None;
	TSoftClassPtr<AMA_RoomRewardActor> LastOfferClass;
	int32 CurrentRerollCost = 5;

	TArray<TWeakObjectPtr<AMA_RoomRewardActor>> SpawnedItems;
};
