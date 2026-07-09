#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_ShopManager_Dep.generated.h"

class AMA_ShopSlotActor_Dep;
class AMA_ShopRerollActor_Dep;
class AMA_RoomRewardActor;
class UMA_RunSubsystem;

/**
 * 레벨에 배치되는 Shop 코디네이터 액터.
 * ShopSlot들과 RerollActor를 레퍼런스로 들고, 아이템 생성·리롤 비용 관리를 담당한다.
 *
 * [레벨 배치 시 설정 방법]
 * 1. 이 액터를 레벨에 배치한다.
 * 2. 디테일 패널 > Slots 배열에 레벨의 ShopSlotActor들을 연결한다.
 * 3. 디테일 패널 > RerollActor에 레벨의 ShopRerollActor를 연결한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_ShopManager_Dep : public AActor
{
	GENERATED_BODY()

public:
	AMA_ShopManager_Dep();

	/** RerollActor가 상호작용 시 호출. Soul 차감 + 아이템 재생성. 성공 시 true. */
	bool TryReroll();

	int32 GetCurrentRerollCost() const { return CurrentRerollCost; }

	/** SlotActor가 구매 완료 후 호출. 현재는 추가 처리 없음 (확장 여지). */
	void OnSlotPurchased(AMA_ShopSlotActor_Dep* Slot);

protected:
	virtual void BeginPlay() override;

	/** 레벨에 배치된 ShopSlotActor들. 디테일 패널에서 직접 연결. */
	UPROPERTY(EditInstanceOnly, Category = "Shop", meta = (ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 슬롯 목록입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TArray<TObjectPtr<AMA_ShopSlotActor_Dep>> Slots;

	/** 레벨에 배치된 ShopRerollActor. 디테일 패널에서 직접 연결. */
	UPROPERTY(EditInstanceOnly, Category = "Shop", meta = (ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 리롤 액터입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TObjectPtr<AMA_ShopRerollActor_Dep> RerollActor;

	/** 첫 리롤 비용. 이후 리롤 시마다 2배 증가. */
	UPROPERTY(EditAnywhere, Category = "Shop|Reroll", meta = (ClampMin = "1", ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 리롤 비용입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	int32 BaseRerollCost = 10;

private:
	void InitializeShop();
	void GenerateItemsForSlots();

	/** 직전 라운드(리롤 전)에 제시됐던 아이템 클래스. 현재 라운드에서 제외. */
	TSet<TSoftClassPtr<AMA_RoomRewardActor>> PreviousRoundClasses;

	/** 현재 라운드에 제시 중인 아이템 클래스. 리롤 시 PreviousRound로 이동. */
	TSet<TSoftClassPtr<AMA_RoomRewardActor>> CurrentRoundClasses;

	int32 CurrentRerollCost = 10;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;
};
