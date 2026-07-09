#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_PassiveEffectRegistryDataAsset.generated.h"

/**
 * 게임플레이 태그 → 패시브 효과 클래스 매핑 테이블.
 *
 * CombatComponent가 이 에셋을 참조하며, PersistentTags가 변경될 때마다
 * Entries를 순회해 보유 태그에 해당하는 패시브 효과를 활성화/비활성화한다.
 *
 * 에디터에서 이 DataAsset을 생성(우클릭 → Miscellaneous → Data Asset)하고
 * CombatComponent의 PassiveEffectRegistry 슬롯에 할당하면 된다.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_PassiveEffectRegistryDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 태그 → 패시브 효과 클래스 매핑.
	 * 플레이어가 Key 태그를 보유하면 Value 클래스의 인스턴스가 생성되고 OnActivated가 호출된다.
	 * 태그를 잃으면 OnDeactivated가 호출되고 인스턴스가 제거된다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects")
	TMap<FGameplayTag, TSubclassOf<UMA_PassiveEffect>> Entries;
};
