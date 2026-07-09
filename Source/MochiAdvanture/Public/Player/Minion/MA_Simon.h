#pragma once

#include "CoreMinimal.h"
#include "Player/Minion/MA_MinionBase.h"
#include "MA_Simon.generated.h"

/**
 * 플레이어가 공격할 때 같이 공격하는 소환수.
 *
 * - InitializeMinion: CombatComponent::OnAttackFired에 바인딩.
 * - 플레이어가 FireProjectile을 호출할 때마다 FireAtNearestEnemy() 실행.
 * - EndPlay: 바인딩 해제.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API AMA_Simon : public AMA_MinionBase
{
	GENERATED_BODY()

public:
	virtual void InitializeMinion(AMA_CharacterBase* OwnerCharacter) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void OnPlayerAttacked();

	FDelegateHandle AttackDelegateHandle;
};
