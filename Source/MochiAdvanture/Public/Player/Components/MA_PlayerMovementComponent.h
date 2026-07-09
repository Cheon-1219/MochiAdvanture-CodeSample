#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MA_PlayerMovementComponent.generated.h"

/**
 * 구르기 거리 스케일링을 지원하는 플레이어 전용 CharacterMovementComponent.
 * 구르기 AnimNotifyState 동안 DodgeDistanceScale을 루트 모션 이동량에 곱한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_PlayerMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	/** 구르기 중 루트 모션 이동량 배율. AnimNotifyState_DodgeRootMotionScale이 설정/복구. 평소 1.f. */
	float DodgeDistanceScale = 1.f;

	/**
	 * 구르기 중 이동할 월드 방향 (정규화). Dodge() 호출 시 설정, NotifyEnd에서 ZeroVector로 초기화.
	 * ZeroVector일 때는 방향 오버라이드 없이 루트모션 원본 방향 그대로 사용.
	 */
	FVector DodgeWorldDir = FVector::ZeroVector;

protected:
	virtual FVector ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity, const FVector& CurrentVelocity) const override;
};
