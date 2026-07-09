#pragma once

#include "CoreMinimal.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "MA_LaserActor.generated.h"

/**
 * 즉시 판정 레이저 빔 액터.
 * InitializeProjectile 호출 시 전방으로 LineTrace를 수행해 적에게 즉시 데미지를 입히고,
 * Niagara 빔 VFX를 FlashDuration 동안 표시한 뒤 소멸한다.
 *
 * 빔 끝 위치 결정 우선순위:
 *   1. Pierce 소진 시 → 마지막 피격 적의 위치
 *   2. 벽/장애물 충돌 시 → 충돌 지점
 *   3. 위 둘 다 없을 때 → Range 끝점
 */
UCLASS()
class MOCHIADVANTURE_API AMA_LaserActor : public AMA_ProjectileBase
{
	GENERATED_BODY()

public:
	AMA_LaserActor();

	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams) override;
	virtual void HandleRoomClearCleanup_Implementation() override;
	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void TryDestroy() override;

	/** 빔 VFX가 표시되는 시간 (초). 이후 소멸. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float FlashDuration = 0.2f;

	/**
	 * 데미지 판정 Sweep의 기본 반지름 (cm).
	 * 실제 반지름 = BaseSweepRadius * InitParams.Scale.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float BaseSweepRadius = 15.f;

	/** Range에 곱해지는 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float RangeMultiplier = 1.f;

	/**
	 * Niagara 빔 시스템의 끝점 벡터 파라미터 이름.
	 * 사용하는 Niagara 에셋의 BeamEnd 파라미터 이름과 일치해야 한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	FName BeamEndParamName = FName("BeamEnd");

	/**
	 * Niagara 빔 시스템의 두께/너비 float 파라미터 이름.
	 * InitParams.Scale 값을 이 이름으로 Niagara에 전달한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	FName BeamWidthParamName = FName("BeamWidth");

	/** 데미지 판정 영역 DrawDebug 지속 시간 (초). 0이면 비활성. */
	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Debug")
	float DebugDrawDuration = 0.f;

private:
	/**
	 * StartLocation에서 Direction 방향으로 Range 거리까지 트레이스.
	 * 벽을 만나면 거기서 종료. AI 캐릭터에게 Pierce 횟수만큼 데미지 적용.
	 * @return 빔의 실제 끝점 (월드 좌표)
	 */
	FVector PerformLaserTrace(const FVector& InStartLocation, const FVector& Direction, float Range, int32 InPierce);

	/** InitializeProjectile에서 계산된 실제 Sweep 반지름. PerformLaserTrace와 DrawDebug에서 공유. */
	float SweepRadius = 15.f;

	FTimerHandle DestroyTimerHandle;
};
