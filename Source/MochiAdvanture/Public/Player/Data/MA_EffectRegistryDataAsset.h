#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "MA_EffectRegistryDataAsset.generated.h"

/**
 * 게임플레이 태그 → 투사체 효과 클래스 매핑 테이블.
 *
 * CombatComponent가 이 에셋을 참조하며, PersistentTags가 변경될 때마다
 * Entries를 순회해 보유 태그에 해당하는 효과 인스턴스를 ActiveEffects에 추가한다.
 *
 * 에디터에서 이 DataAsset을 생성(우클릭 → Miscellaneous → Data Asset)하고
 * CombatComponent의 ProjectileEffectRegistry 슬롯에 할당하면 된다.
 *
 * ※ 패시브 효과(소환수, 정지 버프 등)는 MA_PassiveEffectRegistryDataAsset을 사용한다.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_ProjectileEffectRegistryDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 태그 → 투사체 효과 클래스 매핑.
	 * 플레이어가 Key 태그를 보유하면 Value 클래스의 인스턴스가 ActiveEffects에 추가된다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects")
	TMap<FGameplayTag, TSubclassOf<UMA_ProjectileEffect>> Entries;
};
