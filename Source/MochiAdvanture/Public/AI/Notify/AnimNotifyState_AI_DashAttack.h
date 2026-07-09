#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_AI_DashAttack.generated.h"

class AMA_AICharacterBase;
class UDamageType;
class UCharacterMovementComponent;

struct FDashAttackRuntimeState
{
	FVector DashDirection = FVector::ZeroVector;
	FVector DashStartLocation = FVector::ZeroVector;
	FVector PreviousLocation = FVector::ZeroVector;
	float DashDuration = 0.f;
	float DashElapsed = 0.f;
	float TargetDistance = 0.f;
	float AppliedDistance = 0.f;
	float TravelledDistance = 0.f;
	bool bFinished = false;
	bool bStoppedByBlockingHit = false;

	bool bOriginalUseControllerDesiredRotation = false;
	bool bOriginalOrientRotationToMovement = false;
	bool bOriginalRequestedMoveUseAcceleration = false;
	float OriginalGroundFriction = 0.f;
	float OriginalBrakingDecelerationWalking = 0.f;

	TSet<TWeakObjectPtr<AActor>> DamagedActors;
	TMap<TWeakObjectPtr<AActor>, float> LastDamageTimes;
};

/**
 * Telegraph로 예고한 방향을 따라 AI를 돌진시키고, 돌진 구간 전체에 데미지 판정을 수행한다.
 */
UCLASS()
class MOCHIADVANTURE_API UAnimNotifyState_AI_DashAttack : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	/** 같은 이름의 Telegraph 캡처 회전을 돌진 방향으로 사용한다. 비어 있거나 캡처가 없으면 현재 AI Forward를 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash")
	FName TelegraphName = TEXT("Dash");

	/** NotifyState 종료 후 데미지 없이 이어지는 짧은 미끄러짐 속도. 기본 돌진 평균 속도에 곱한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash|Slide", meta = (ClampMin = "0.0"))
	float PostDashSlideSpeedMultiplier = 0.35f;

	/** NotifyState 종료 후 미끄러짐 동안 사용할 지면 마찰. 낮을수록 더 오래 미끄러진다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash|Slide", meta = (ClampMin = "0.0"))
	float PostDashSlideGroundFriction = 2.f;

	/** NotifyState 종료 후 미끄러짐 동안 사용할 감속값. 높을수록 빨리 멈춘다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash|Slide", meta = (ClampMin = "0.0"))
	float PostDashSlideBrakingDeceleration = 2800.f;

	/** 미끄러짐용 마찰/감속 값을 원래대로 돌려놓기까지의 시간. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash|Slide", meta = (ClampMin = "0.0"))
	float PostDashSlideRestoreDelay = 0.18f;

	/** 벽 등 blocking hit가 발생하면 돌진 이동을 즉시 종료한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash")
	bool bStopOnBlockingHit = true;

	/** 돌진 중 AIController의 MoveTo 이동을 중단한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash")
	bool bStopControllerMovement = true;

	/** 돌진 중 CharacterMovement의 컨트롤러/이동 방향 회전을 잠시 끄고 캡처 방향으로 고정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash")
	bool bLockRotationDuringDash = true;

	/** X=전후, Y=좌우, Z=높이 반크기. DashDirection 기준으로 회전한 박스가 이전 위치에서 현재 위치까지 sweep된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FVector DamageHalfExtent = FVector(80.f, 80.f, 100.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UDamageType> DamageTypeClass;

	/** true이면 돌진 1회 동안 대상당 한 번만 피해를 준다. false이면 DamageInterval마다 다시 피해를 줄 수 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	bool bHitOncePerTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0", EditCondition = "!bHitOncePerTarget"))
	float DamageInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bDrawDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0.0"))
	float DebugDrawTime = 0.25f;

private:
	TMap<TWeakObjectPtr<USkeletalMeshComponent>, FDashAttackRuntimeState> RuntimeStates;

	AMA_AICharacterBase* GetOwnerCharacter(USkeletalMeshComponent* MeshComp) const;
	FVector ResolveDashDirection(AMA_AICharacterBase* Character) const;
	float ResolveDashDuration(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration) const;
	float ResolveDashDistance(AMA_AICharacterBase* Character) const;
	void StartPostDashSlide(AMA_AICharacterBase* Character, const FDashAttackRuntimeState& State) const;
	void ApplyDashDamage(AMA_AICharacterBase* Character, FDashAttackRuntimeState& State, const FVector& StartLocation, const FVector& EndLocation) const;
	void RestoreMovementSettings(AMA_AICharacterBase* Character, const FDashAttackRuntimeState& State) const;
};
