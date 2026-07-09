#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_DodgeRootMotionScale.generated.h"

class UMA_PlayerMovementComponent;

/**
 * 구르기 몽타주에 배치해 MaxSpeed 비율을 RootMotionTranslationScaleFactor에 적용한다.
 * NotifyBegin: FinalStats.MaxSpeed / BaseStats.MaxSpeed를 CharacterMovement에 설정.
 * NotifyEnd:   RootMotionTranslationScaleFactor를 1.0으로 복구.
 */
UCLASS()
class MOCHIADVANTURE_API UAnimNotifyState_DodgeRootMotionScale : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
