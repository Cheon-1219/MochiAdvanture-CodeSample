#include "Player/Components/MA_PlayerMovementComponent.h"

FVector UMA_PlayerMovementComponent::ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity, const FVector& CurrentVelocity) const
{
	FVector AdjustedVelocity = RootMotionVelocity * DodgeDistanceScale;

	// 구르기 월드 방향이 지정돼 있으면 방향을 교체하고 속도 크기만 루트모션에서 가져온다.
	if (!DodgeWorldDir.IsNearlyZero())
	{
		AdjustedVelocity = DodgeWorldDir * AdjustedVelocity.Size();
	}

	return Super::ConstrainAnimRootMotionVelocity(AdjustedVelocity, CurrentVelocity);
}
