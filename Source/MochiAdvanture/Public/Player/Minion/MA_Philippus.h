#pragma once

#include "CoreMinimal.h"
#include "Player/Minion/MA_MinionBase.h"
#include "MA_Philippus.generated.h"

/**
 * 일정 시간마다 범위 내 가장 가까운 적에게 자동으로 공격하는 소환수.
 *
 * - InitializeMinion: BaseFireInterval마다 FireAtNearestEnemy()를 호출하는 타이머 시작.
 * - 범위(DetectionRadius)와 발사 간격(BaseFireInterval) 모두 에디터에서 조정 가능.
 * - EndPlay: 타이머 해제.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API AMA_Philippus : public AMA_MinionBase
{
	GENERATED_BODY()

public:
	virtual void InitializeMinion(AMA_CharacterBase* OwnerCharacter) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 자동 공격 간격 (초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Philippus|Stat Receive", meta = (ToolTip = "Philippus 자동 공격 간격의 기본값입니다. 최종 간격 = BaseFireInterval / (1 + Final AttackSpeed * AttackSpeedReceiveMultiplier). 값이 작을수록 소환수가 더 자주 공격합니다."))
	float BaseFireInterval = 2.f;

private:
	void OnFireTimer();

	FTimerHandle FireTimerHandle;
};
