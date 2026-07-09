#include "Player/Passive/Effects/MA_DamageTypeDamageScaleEffect.h"

#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

void UMA_DamageTypeDamageScaleEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);

	CachedCharacter = Character;
}

void UMA_DamageTypeDamageScaleEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);

	const UMA_DamageTypeDamageScaleEffect* Other = Cast<UMA_DamageTypeDamageScaleEffect>(Stack);
	if (!Other || !CachedCharacter)
	{
		return;
	}

	if (!Other->DamageTypeClass || FMath::IsNearlyZero(Other->DamageScale))
	{
		return;
	}

	DamageTypeClass = Other->DamageTypeClass;
	DamageScale += Other->DamageScale;

	if (AMA_PlayerStateBase* PlayerState = CachedCharacter->GetMAPlayerState())
	{
		FMA_DamageTypeScaleModifier Modifier;
		Modifier.DamageTypeClass = Other->DamageTypeClass;
		Modifier.DamageScale = Other->DamageScale;
		PlayerState->AddDamageTypeScaleModifier(Modifier);
	}
}
