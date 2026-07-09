#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_ShopSlotActor_Dep.generated.h"

class AMA_RoomRewardActor;
class AMA_ShopManager_Dep;

/**
 * 레벨에 배치되는 Shop 아이템 슬롯.
 * ShopManager가 AssignItem()으로 아이템을 할당하면 해당 아이템 액터를 스폰하고
 * InfoWidget에 아이템 정보 + Soul 비용을 표시한다.
 * 플레이어가 E키를 누르면 Soul을 차감하고 아이템 효과를 적용한다.
 *
 * [디테일 패널 설정]
 * - RarityWeights: 등급별 아이템 등장 가중치 (0이면 해당 등급 미등장)
 * - RarityCosts  : 등급별 구매에 필요한 Soul 수
 */
UCLASS()
class MOCHIADVANTURE_API AMA_ShopSlotActor_Dep : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_ShopSlotActor_Dep();

	/** Manager가 호출. 아이템 스폰 + InfoWidget 갱신. */
	void AssignItem(TSoftClassPtr<AMA_RoomRewardActor> ItemClass, EMA_RewardRarity Rarity);

	/** Manager가 리롤 시 호출. 현재 스폰 아이템 제거 + 슬롯 초기화. */
	void ClearItem();

	/** Manager가 BeginPlay에서 자신을 등록할 때 호출. */
	void SetOwningManager(AMA_ShopManager_Dep* Manager) { OwningManager = Manager; }

	const TMap<EMA_RewardRarity, float>& GetRarityWeights() const { return RarityWeights; }
	TSoftClassPtr<AMA_RoomRewardActor> GetCurrentItemClass() const { return CurrentItemClass; }
	bool HasItem() const { return bHasItem; }

	/** 등급별 등장 가중치. 디테일 패널에서 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Weights", meta = (ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 등장 가중치입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TMap<EMA_RewardRarity, float> RarityWeights;

	/** 등급별 구매 비용. 디테일 패널에서 설정. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Cost", meta = (ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 등급별 비용입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TMap<EMA_RewardRarity, int32> RarityCosts;

protected:
	virtual void OnInteracted(AMA_CharacterBase* Player) override;
	virtual void ShowInfoWidget() override;

private:
	bool TryPurchase(AMA_CharacterBase* Player);

	UPROPERTY()
	TObjectPtr<AMA_RoomRewardActor> SpawnedItem;

	UPROPERTY()
	TObjectPtr<AMA_ShopManager_Dep> OwningManager;

	TSoftClassPtr<AMA_RoomRewardActor> CurrentItemClass;
	EMA_RewardRarity CurrentRarity = EMA_RewardRarity::None;
	int32 CurrentCost = 0;
	bool bHasItem = false;
};
