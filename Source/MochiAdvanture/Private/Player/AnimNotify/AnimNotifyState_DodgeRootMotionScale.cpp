#include "Player/AnimNotify/AnimNotifyState_DodgeRootMotionScale.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_PlayerMovementComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

FString UAnimNotifyState_DodgeRootMotionScale::GetNotifyName_Implementation() const
{
	return TEXT("DodgeRootMotionScale");
}

void UAnimNotifyState_DodgeRootMotionScale::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;

	UMA_PlayerMovementComponent* MoveComp = Character->GetMAMovementComponent();
	if (!MoveComp) return;

	float DistanceScale = 1.f;
	if (const AMA_PlayerStateBase* PS = Character->GetMAPlayerState())
	{
		const float BaseMaxSpeed = FMath::Max(PS->GetBaseStats().MaxSpeed, KINDA_SMALL_NUMBER);
		DistanceScale = PS->GetFinalStats().MaxSpeed / BaseMaxSpeed;
	}

	MoveComp->DodgeDistanceScale = DistanceScale;
}

void UAnimNotifyState_DodgeRootMotionScale::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;

	UMA_PlayerMovementComponent* MoveComp = Character->GetMAMovementComponent();
	if (!MoveComp) return;

	MoveComp->DodgeDistanceScale = 1.f;
	MoveComp->DodgeWorldDir = FVector::ZeroVector;
}
