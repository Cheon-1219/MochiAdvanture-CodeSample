#include "Player/Passive/Effects/MA_SetBonusProjectileEffect.h"

void UMA_SetBonusProjectileEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_SetBonusProjectileEffect* Other = Cast<UMA_SetBonusProjectileEffect>(Stack);
	if (!Other)
	{
		return;
	}

	ExtraProjectileCount += Other->ExtraProjectileCount;
	DamageMultiplier += Other->DamageMultiplier;
	SpreadAngleAdd += Other->SpreadAngleAdd;

	if (Other->ProjectileClass)
	{
		ProjectileClass = Other->ProjectileClass;
	}

	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;
	bInheritSourceMaterial = Other->bInheritSourceMaterial;
}

void UMA_SetBonusProjectileEffect::CollectProjectileVolleySlots(const FMAAdditionalProjectileFireContext& Context, TArray<FMAProjectileVolleySlot>& OutSlots, float& SpreadAngle)
{
	if (ExtraProjectileCount <= 0 || DamageMultiplier <= 0.f)
	{
		return;
	}

	TSubclassOf<AMA_ProjectileBase> EffectiveProjectileClass = ProjectileClass ? ProjectileClass : Context.ProjectileClass;
	if (!EffectiveProjectileClass)
	{
		return;
	}

	FMAProjectileInitParams Params = Context.SourceParams;
	Params.Damage = Context.SourceParams.Damage * DamageMultiplier;
	Params.DamageTypeClass = DamageTypeClass ? DamageTypeClass : Context.SourceParams.DamageTypeClass;

	if (!bCanTriggerProjectileEffects)
	{
		Params.Effects.Reset();
	}

	if (!bInheritSourceMaterial)
	{
		Params.Material = nullptr;
	}

	for (int32 Index = 0; Index < ExtraProjectileCount; ++Index)
	{
		FMAProjectileVolleySlot Slot;
		Slot.ProjectileClass = EffectiveProjectileClass;
		Slot.Params = Params;
		OutSlots.Add(Slot);
	}

	SpreadAngle += SpreadAngleAdd;
}
