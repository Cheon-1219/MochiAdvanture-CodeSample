#include "Player/AnimNotify/AnimNotifyState_ChargeCameraEffect.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CameraEffectComponent.h"

FString UAnimNotifyState_ChargeCameraEffect::GetNotifyName_Implementation() const
{
	return TEXT("ChargeCameraEffect");
}

void UAnimNotifyState_ChargeCameraEffect::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;

	UMA_CameraEffectComponent* CameraEffectComponent = Character->GetMACameraEffectComponent();
	if (!CameraEffectComponent) return;

	float EffectiveDuration = TotalDuration;
	if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			const float PlayRate = FMath::Max(AnimInstance->Montage_GetPlayRate(Montage), KINDA_SMALL_NUMBER);
			EffectiveDuration = TotalDuration / PlayRate;
		}
	}

	CameraEffectComponent->StartChargeCameraEffect(EffectiveDuration, Settings);
}

void UAnimNotifyState_ChargeCameraEffect::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(MeshComp->GetOwner());
	if (!Character) return;

	UMA_CameraEffectComponent* CameraEffectComponent = Character->GetMACameraEffectComponent();
	if (!CameraEffectComponent) return;

	CameraEffectComponent->StopChargeCameraEffect();
}
