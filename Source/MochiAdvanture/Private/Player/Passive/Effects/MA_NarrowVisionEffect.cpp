#include "Player/Passive/Effects/MA_NarrowVisionEffect.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CameraEffectComponent.h"

namespace
{
	const FName NarrowVisionArmOffsetName(TEXT("NarrowVision"));
}

void UMA_NarrowVisionEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character) return;
	CachedCameraEffectComponent = Character->GetMACameraEffectComponent();
	if (!CachedCameraEffectComponent) return;

	CachedCameraEffectComponent->SetArmLengthOffset(NarrowVisionArmOffsetName, ArmLengthDelta);
}

void UMA_NarrowVisionEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	if (!CachedCameraEffectComponent) return;

	CachedCameraEffectComponent->ClearArmLengthOffset(NarrowVisionArmOffsetName);
	CachedCameraEffectComponent = nullptr;
}

void UMA_NarrowVisionEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_NarrowVisionEffect* Other = Cast<UMA_NarrowVisionEffect>(Stack);
	if (!Other) return;

	ArmLengthDelta += Other->ArmLengthDelta;

	if (CachedCameraEffectComponent)
	{
		CachedCameraEffectComponent->SetArmLengthOffset(NarrowVisionArmOffsetName, ArmLengthDelta);
	}
}
