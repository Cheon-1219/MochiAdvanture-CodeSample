#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/Minion/MA_MinionBase.h"
#include "MA_SummonEffect.generated.h"

/**
 * 소환수를 소환하는 패시브 효과.
 *
 * - OnActivated: CachedCharacter 세팅만 수행 (인스턴스 준비 단계).
 * - AddStack: RoomRewardActor의 PassiveEffectModifier가 적용될 때 실제 소환 수행.
 *             같은 소환수는 중첩되지 않으며 1기만 유지.
 * - OnDeactivated: 모든 소환수를 제거한다.
 *
 * 공격 트리거 방식은 각 소환수 클래스(AMA_Simon, AMA_Philippus 등)가 직접 처리한다.
 *
 * 에디터 설정:
 *   MinionClass - 스폰할 소환수 Blueprint 클래스 (AMA_MinionBase 서브클래스)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_SummonEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	/** 스폰할 소환수 클래스. AMA_MinionBase를 부모로 하는 Blueprint를 지정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Summon", meta = (ToolTip = "스폰할 소환수 클래스입니다. AMA_MinionBase를 부모로 하는 Blueprint를 지정합니다."))
	TSubclassOf<AMA_MinionBase> MinionClass;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;

	/** AddStack 호출마다 소환수 1기를 추가로 스폰. */
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

	virtual bool NeedsTick() const override { return false; }

private:
	void SpawnMinion();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	/** 현재 활성화된 소환수 목록. OnDeactivated에서 전부 Destroy. */
	UPROPERTY()
	TArray<TObjectPtr<AMA_MinionBase>> SpawnedMinions;
};
