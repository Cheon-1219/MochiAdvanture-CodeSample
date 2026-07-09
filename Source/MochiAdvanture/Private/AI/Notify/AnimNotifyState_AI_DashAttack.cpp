#include "AI/Notify/AnimNotifyState_AI_DashAttack.h"

#include "AI/MA_AICharacterBase.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"

FString UAnimNotifyState_AI_DashAttack::GetNotifyName_Implementation() const
{
	return TEXT("DashAttack");
}

void UAnimNotifyState_AI_DashAttack::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	AMA_AICharacterBase* Character = GetOwnerCharacter(MeshComp);
	if (!Character)
	{
		return;
	}

	UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	if (bStopControllerMovement)
	{
		if (AAIController* AIController = Cast<AAIController>(Character->GetController()))
		{
			AIController->StopMovement();
		}
	}

	FDashAttackRuntimeState State;
	State.DashDirection = ResolveDashDirection(Character);
	State.DashStartLocation = Character->GetActorLocation();
	State.PreviousLocation = State.DashStartLocation;
	State.DashDuration = ResolveDashDuration(MeshComp, Animation, TotalDuration);
	State.TargetDistance = ResolveDashDistance(Character);
	State.bOriginalUseControllerDesiredRotation = MovementComp->bUseControllerDesiredRotation;
	State.bOriginalOrientRotationToMovement = MovementComp->bOrientRotationToMovement;
	State.bOriginalRequestedMoveUseAcceleration = MovementComp->bRequestedMoveUseAcceleration;
	State.OriginalGroundFriction = MovementComp->GroundFriction;
	State.OriginalBrakingDecelerationWalking = MovementComp->BrakingDecelerationWalking;

	if (bLockRotationDuringDash)
	{
		const FRotator DashRotation = State.DashDirection.Rotation();
		Character->SetActorRotation(FRotator(0.f, DashRotation.Yaw, 0.f));
		MovementComp->bUseControllerDesiredRotation = false;
		MovementComp->bOrientRotationToMovement = false;
		MovementComp->bRequestedMoveUseAcceleration = false;
	}

	RuntimeStates.Add(MeshComp, State);
}

void UAnimNotifyState_AI_DashAttack::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	FDashAttackRuntimeState* State = RuntimeStates.Find(MeshComp);
	if (!State || State->bFinished)
	{
		return;
	}

	AMA_AICharacterBase* Character = GetOwnerCharacter(MeshComp);
	if (!Character)
	{
		RuntimeStates.Remove(MeshComp);
		return;
	}

	UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	const FVector StartLocation = Character->GetActorLocation();
	State->PreviousLocation = StartLocation;

	const float Duration = FMath::Max(State->DashDuration, KINDA_SMALL_NUMBER);
	State->DashElapsed = FMath::Min(State->DashElapsed + FMath::Max(FrameDeltaTime, 0.f), Duration);

	const float Alpha = FMath::Clamp(State->DashElapsed / Duration, 0.f, 1.f);
	const float DesiredDistance = FMath::Max(State->TargetDistance, 0.f) * Alpha;
	float MoveDistance = FMath::Max(DesiredDistance - State->AppliedDistance, 0.f);
	State->AppliedDistance = DesiredDistance;

	if (MoveDistance <= KINDA_SMALL_NUMBER)
	{
		if (Alpha >= 1.f)
		{
			State->bFinished = true;
		}
		return;
	}

	const FVector Delta = State->DashDirection * MoveDistance;
	FHitResult MoveHit;
	MovementComp->SafeMoveUpdatedComponent(Delta, Character->GetActorRotation(), true, MoveHit);

	const FVector EndLocation = Character->GetActorLocation();
	State->TravelledDistance += FVector::Dist2D(StartLocation, EndLocation);

	ApplyDashDamage(Character, *State, StartLocation, EndLocation);

	if (bStopOnBlockingHit && MoveHit.bBlockingHit)
	{
		State->bStoppedByBlockingHit = true;
		State->bFinished = true;
	}
	else if (Alpha >= 1.f)
	{
		State->bFinished = true;
	}
}

void UAnimNotifyState_AI_DashAttack::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	FDashAttackRuntimeState* State = RuntimeStates.Find(MeshComp);
	if (!State)
	{
		return;
	}

	if (AMA_AICharacterBase* Character = GetOwnerCharacter(MeshComp))
	{
		RestoreMovementSettings(Character, *State);
		StartPostDashSlide(Character, *State);
	}

	RuntimeStates.Remove(MeshComp);
}

AMA_AICharacterBase* UAnimNotifyState_AI_DashAttack::GetOwnerCharacter(USkeletalMeshComponent* MeshComp) const
{
	return MeshComp ? Cast<AMA_AICharacterBase>(MeshComp->GetOwner()) : nullptr;
}

FVector UAnimNotifyState_AI_DashAttack::ResolveDashDirection(AMA_AICharacterBase* Character) const
{
	if (!Character)
	{
		return FVector::ForwardVector;
	}

	FVector Direction = FVector::ZeroVector;
	if (TelegraphName != NAME_None)
	{
		const TMap<FName, FCapturedTelegraphData>& CapturedTelegraphMap = Character->GetCapturedTelegraphMap();
		if (const FCapturedTelegraphData* CapturedTelegraph = CapturedTelegraphMap.Find(TelegraphName))
		{
			Direction = CapturedTelegraph->WorldRotation.Vector();
		}
	}

	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector();
	}

	Direction.Z = 0.f;
	return Direction.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
}

float UAnimNotifyState_AI_DashAttack::ResolveDashDuration(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration) const
{
	float EffectiveDuration = FMath::Max(TotalDuration, 0.f);
	if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		if (UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr)
		{
			const float PlayRate = FMath::Max(AnimInstance->Montage_GetPlayRate(Montage), KINDA_SMALL_NUMBER);
			EffectiveDuration = EffectiveDuration / PlayRate;
		}
	}

	return FMath::Max(EffectiveDuration, KINDA_SMALL_NUMBER);
}

float UAnimNotifyState_AI_DashAttack::ResolveDashDistance(AMA_AICharacterBase* Character) const
{
	if (Character && TelegraphName != NAME_None)
	{
		const TMap<FName, FCapturedTelegraphData>& CapturedTelegraphMap = Character->GetCapturedTelegraphMap();
		if (const FCapturedTelegraphData* CapturedTelegraph = CapturedTelegraphMap.Find(TelegraphName))
		{
			const float TelegraphHalfLength = FMath::Max(CapturedTelegraph->HalfExtent.X, CapturedTelegraph->HalfExtent.Y);
			const float TelegraphLength = TelegraphHalfLength * 2.f;
			if (TelegraphLength > KINDA_SMALL_NUMBER)
			{
				return TelegraphLength;
			}
		}
	}

	return 0.f;
}

void UAnimNotifyState_AI_DashAttack::StartPostDashSlide(AMA_AICharacterBase* Character, const FDashAttackRuntimeState& State) const
{
	if (!Character || State.bStoppedByBlockingHit || PostDashSlideSpeedMultiplier <= 0.f)
	{
		return;
	}

	UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	const float DashDuration = FMath::Max(State.DashDuration, KINDA_SMALL_NUMBER);
	const float DashAverageSpeed = FMath::Max(State.TargetDistance, 0.f) / DashDuration;
	const float SlideSpeed = DashAverageSpeed * PostDashSlideSpeedMultiplier;
	if (SlideSpeed <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	MovementComp->GroundFriction = FMath::Max(PostDashSlideGroundFriction, 0.f);
	MovementComp->BrakingDecelerationWalking = FMath::Max(PostDashSlideBrakingDeceleration, 0.f);

	const FVector CurrentVelocity = MovementComp->Velocity;
	const FVector SlideVelocity = State.DashDirection * SlideSpeed;
	MovementComp->Velocity = FVector(SlideVelocity.X, SlideVelocity.Y, CurrentVelocity.Z);

	const float RestoreDelay = FMath::Max(PostDashSlideRestoreDelay, 0.f);
	if (RestoreDelay <= 0.f)
	{
		MovementComp->GroundFriction = State.OriginalGroundFriction;
		MovementComp->BrakingDecelerationWalking = State.OriginalBrakingDecelerationWalking;
		return;
	}

	TWeakObjectPtr<AMA_AICharacterBase> WeakCharacter(Character);
	const float OriginalGroundFriction = State.OriginalGroundFriction;
	const float OriginalBrakingDecelerationWalking = State.OriginalBrakingDecelerationWalking;

	FTimerHandle RestoreTimerHandle;
	Character->GetWorldTimerManager().SetTimer(
		RestoreTimerHandle,
		FTimerDelegate::CreateWeakLambda(Character, [WeakCharacter, OriginalGroundFriction, OriginalBrakingDecelerationWalking]()
		{
			AMA_AICharacterBase* SlideCharacter = WeakCharacter.Get();
			if (!SlideCharacter)
			{
				return;
			}

			if (UCharacterMovementComponent* SlideMovementComp = SlideCharacter->GetCharacterMovement())
			{
				SlideMovementComp->GroundFriction = OriginalGroundFriction;
				SlideMovementComp->BrakingDecelerationWalking = OriginalBrakingDecelerationWalking;
			}
		}),
		RestoreDelay,
		false
	);
}

void UAnimNotifyState_AI_DashAttack::ApplyDashDamage(AMA_AICharacterBase* Character, FDashAttackRuntimeState& State, const FVector& StartLocation, const FVector& EndLocation) const
{
	UWorld* World = Character ? Character->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const FVector PositiveHalfExtent(
		FMath::Max(DamageHalfExtent.X, 1.f),
		FMath::Max(DamageHalfExtent.Y, 1.f),
		FMath::Max(DamageHalfExtent.Z, 1.f)
	);

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AIDashAttackDamage), false, Character);

	const FQuat DamageRotation = State.DashDirection.Rotation().Quaternion();
	const bool bMoved = !StartLocation.Equals(EndLocation, KINDA_SMALL_NUMBER);

	TSet<TWeakObjectPtr<AActor>> UniqueTargets;
	bool bHit = false;
	if (bMoved)
	{
		TArray<FHitResult> HitResults;
		bHit = World->SweepMultiByObjectType(
			HitResults,
			StartLocation,
			EndLocation,
			DamageRotation,
			ObjectQueryParams,
			FCollisionShape::MakeBox(PositiveHalfExtent),
			QueryParams
		);

		for (const FHitResult& HitResult : HitResults)
		{
			AActor* ResultActor = HitResult.GetActor();
			if (IsValid(ResultActor) && ResultActor != Character)
			{
				UniqueTargets.Add(ResultActor);
			}
		}
	}
	else
	{
		TArray<FOverlapResult> OverlapResults;
		bHit = World->OverlapMultiByObjectType(
			OverlapResults,
			EndLocation,
			DamageRotation,
			ObjectQueryParams,
			FCollisionShape::MakeBox(PositiveHalfExtent),
			QueryParams
		);

		for (const FOverlapResult& Result : OverlapResults)
		{
			AActor* ResultActor = Result.GetActor();
			if (IsValid(ResultActor) && ResultActor != Character)
			{
				UniqueTargets.Add(ResultActor);
			}
		}
	}

	if (bDrawDebug)
	{
		const FColor DebugColor = bHit ? FColor::Red : FColor::Green;
		DrawDebugBox(World, StartLocation, PositiveHalfExtent, DamageRotation, DebugColor, false, DebugDrawTime, 0, 2.f);
		if (bMoved)
		{
			DrawDebugBox(World, EndLocation, PositiveHalfExtent, DamageRotation, DebugColor, false, DebugDrawTime, 0, 2.f);
			DrawDebugLine(World, StartLocation, EndLocation, DebugColor, false, DebugDrawTime, 0, 2.f);
		}
	}

	if (!bHit)
	{
		return;
	}

	const float CurrentTime = World->GetTimeSeconds();
	const float FinalDamage = Character->GetFinalDamage(DamageMultiplier);
	AController* InstigatorController = Character->GetController();

	for (const TWeakObjectPtr<AActor>& TargetPtr : UniqueTargets)
	{
		AActor* TargetActor = TargetPtr.Get();
		if (!IsValid(TargetActor))
		{
			continue;
		}

		if (bHitOncePerTarget)
		{
			if (State.DamagedActors.Contains(TargetActor))
			{
				continue;
			}

			State.DamagedActors.Add(TargetActor);
		}
		else
		{
			const float* LastDamageTime = State.LastDamageTimes.Find(TargetActor);
			const float Interval = FMath::Max(DamageInterval, 0.f);
			if (LastDamageTime && CurrentTime - *LastDamageTime < Interval)
			{
				continue;
			}

			State.LastDamageTimes.Add(TargetActor, CurrentTime);
		}

		UGameplayStatics::ApplyDamage(TargetActor, FinalDamage, InstigatorController, Character, DamageTypeClass);
	}
}

void UAnimNotifyState_AI_DashAttack::RestoreMovementSettings(AMA_AICharacterBase* Character, const FDashAttackRuntimeState& State) const
{
	if (!Character || !bLockRotationDuringDash)
	{
		return;
	}

	UCharacterMovementComponent* MovementComp = Character->GetCharacterMovement();
	if (!MovementComp)
	{
		return;
	}

	MovementComp->bUseControllerDesiredRotation = State.bOriginalUseControllerDesiredRotation;
	MovementComp->bOrientRotationToMovement = State.bOriginalOrientRotationToMovement;
	MovementComp->bRequestedMoveUseAcceleration = State.bOriginalRequestedMoveUseAcceleration;
}
