#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "MA_ShopRerollActor_Dep.generated.h"

class AMA_ShopManager_Dep;

/**
 * 레벨에 배치되는 리롤 상호작용 액터.
 * Manager를 직접 참조하지 않고, Manager가 SetRerollCost()로 비용을 밀어준다.
 * 플레이어가 E키를 누르면 Manager->TryReroll()을 호출한다.
 *
 * [디테일 패널 설정]
 * - Manager: 같은 레벨의 ShopManager를 연결
 * - InteractInfo: 이름/설명/아이콘 등 정적 정보 설정 (비용은 코드가 자동으로 갱신)
 */
UCLASS()
class MOCHIADVANTURE_API AMA_ShopRerollActor_Dep : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_ShopRerollActor_Dep();

	/** Manager가 비용 변경 시 호출. Manager 레퍼런스 + 비용 저장. 위젯 표시 중이면 즉시 반영. */
	void SetRerollCost(int32 Cost, AMA_ShopManager_Dep* InManager);

protected:
	virtual void OnInteracted(AMA_CharacterBase* Player) override;
	virtual void ShowInfoWidget() override;

	UPROPERTY(EditInstanceOnly, Category = "Shop", meta = (ToolTip = "[DEPRECATED] 기존 월드 슬롯 상점용 매니저 참조입니다. 새 상점은 MA_RunShopNPC를 사용하세요."))
	TObjectPtr<AMA_ShopManager_Dep> Manager;

private:
	void ApplyCostToWidget();

	int32 CachedRerollCost = 0;
};
