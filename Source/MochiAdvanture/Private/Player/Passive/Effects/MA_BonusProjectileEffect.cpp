#include "Player/Passive/Effects/MA_BonusProjectileEffect.h"

#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"

void UMA_BonusProjectileEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	CachedCharacter = Character;
	AttackCount = 0;

	if (AttackInterval == 1)
	{
		ShowReadyVFX();
	}
}

void UMA_BonusProjectileEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	HideReadyVFX();
	CachedCharacter = nullptr;
	AttackCount = 0;
}

void UMA_BonusProjectileEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_BonusProjectileEffect* Other = Cast<UMA_BonusProjectileEffect>(Stack);
	if (!Other) return;

	AttackInterval += Other->AttackInterval;

	if (Other->ProjectileClass)
	{
		ProjectileClass = Other->ProjectileClass;
	}

	if (Other->DamageTypeClass)
	{
		DamageTypeClass = Other->DamageTypeClass;
	}

	BaseDamage += Other->BaseDamage;
	DamageReceiveMultiplier += Other->DamageReceiveMultiplier;
	BasePierce += Other->BasePierce;
	PierceReceiveMultiplier += Other->PierceReceiveMultiplier;
	BaseRange += Other->BaseRange;
	RangeReceiveMultiplier += Other->RangeReceiveMultiplier;
	BaseScale += Other->BaseScale;
	ProjectileScaleReceiveMultiplier += Other->ProjectileScaleReceiveMultiplier;
	BaseProjectileSpeed += Other->BaseProjectileSpeed;
	ProjectileSpeedReceiveMultiplier += Other->ProjectileSpeedReceiveMultiplier;
	BaseProjectileCount += Other->BaseProjectileCount;
	ProjectileCountReceiveMultiplier += Other->ProjectileCountReceiveMultiplier;
	BaseSpreadAngle += Other->BaseSpreadAngle;
	SpreadAngleReceiveMultiplier += Other->SpreadAngleReceiveMultiplier;
	bCanTriggerProjectileEffects = bCanTriggerProjectileEffects || Other->bCanTriggerProjectileEffects;
	bTreatAsPlayerDirectProjectile = bTreatAsPlayerDirectProjectile || Other->bTreatAsPlayerDirectProjectile;

	if (Other->ReadyVFX)
	{
		ReadyVFX = Other->ReadyVFX;
	}

	ReadyVFXOffset = Other->ReadyVFXOffset;
	ReadyVFXScale = Other->ReadyVFXScale;

	if (!Other->BoostActivatedMessage.IsEmpty())
	{
		BoostActivatedMessage = Other->BoostActivatedMessage;
		BoostActivatedMessageColor = Other->BoostActivatedMessageColor;
	}

	MergeBoostOverlaySettings(BoostOverlaySettings, Other->BoostOverlaySettings);
}

void UMA_BonusProjectileEffect::OnProjectileFireCompleted(const FMAAdditionalProjectileFireContext& Context)
{
	const int32 EffectiveInterval = AttackInterval;
	++AttackCount;

	if (AttackCount < EffectiveInterval)
	{
		if (AttackCount == EffectiveInterval - 1)
		{
			ShowReadyVFX();
			if (CachedCharacter && !BoostActivatedMessage.IsEmpty())
			{
				CachedCharacter->ShowPlayerMessageImmediate(BoostActivatedMessage, BoostActivatedMessageColor);
			}
		}
		return;
	}

	AttackCount = 0;
	HideReadyVFX();

	if (!CachedCharacter)
	{
		return;
	}

	UWorld* World = CachedCharacter->GetWorld();
	TSubclassOf<AMA_ProjectileBase> EffectiveProjectileClass = ProjectileClass ? ProjectileClass : Context.ProjectileClass;
	if (!World || !EffectiveProjectileClass)
	{
		return;
	}

	const float Damage = ComputeDamage(Context.SourceParams);
	if (Damage <= 0.f)
	{
		return;
	}

	const int32 ProjectileCount = ComputeProjectileCount(Context);
	if (ProjectileCount <= 0)
	{
		return;
	}

	FVector AimDirection = Context.AimDirection;
	AimDirection.Z = 0.f;
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = CachedCharacter->GetActorForwardVector();
		AimDirection.Z = 0.f;
	}
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = FVector::ForwardVector;
	}
	AimDirection.Normalize();

	FMAProjectileInitParams Params;
	Params.Damage = Damage;
	Params.Pierce = ComputePierce(Context.SourceParams);
	Params.Range = ComputeRange(Context.SourceParams);
	Params.Scale = ComputeScale(Context.SourceParams);
	Params.ProjectileSpeed = ComputeProjectileSpeed(Context.SourceParams);
	Params.DamageTypeClass = DamageTypeClass ? DamageTypeClass : Context.SourceParams.DamageTypeClass;
	Params.Material = Context.SourceParams.Material;
	Params.CollisionProfileName = Context.SourceParams.CollisionProfileName;
	Params.EffectContext = Context.SourceParams.EffectContext;
	Params.SourceType = bTreatAsPlayerDirectProjectile ? EMAProjectileSourceType::PlayerDirect : EMAProjectileSourceType::Other;
	if (bCanTriggerProjectileEffects)
	{
		Params.Effects = Context.SourceParams.Effects;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = CachedCharacter;
	SpawnParams.Instigator = CachedCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const float SpreadAngle = ComputeSpreadAngle(Context);
	for (int32 Index = 0; Index < ProjectileCount; ++Index)
	{
		float OffsetYaw = 0.f;
		if (ProjectileCount > 1)
		{
			const float Step = SpreadAngle / static_cast<float>(ProjectileCount);
			OffsetYaw = -SpreadAngle * 0.5f + Step * (static_cast<float>(Index) + 0.5f);
		}

		const FVector FinalDirection = FRotator(0.f, OffsetYaw, 0.f).RotateVector(AimDirection);
		if (Context.bUseTargetLocation)
		{
			Params.TargetLocation = Context.SpawnLocation + FinalDirection * Context.TargetDistance;
		}

		AMA_ProjectileBase* Projectile = World->SpawnActor<AMA_ProjectileBase>(
			EffectiveProjectileClass,
			FTransform(FinalDirection.Rotation(), Context.SpawnLocation),
			SpawnParams
		);

		if (Projectile)
		{
			Projectile->InitializeProjectile(Params);
		}
	}

	if (EffectiveInterval == 1)
	{
		ShowReadyVFX();
	}
}

void UMA_BonusProjectileEffect::ShowReadyVFX()
{
	if (!CachedCharacter)
	{
		return;
	}

	if (ActiveReadyVFXComp)
	{
		PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, true);
		return;
	}

	if (ReadyVFX)
	{
		ActiveReadyVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			ReadyVFX,
			CachedCharacter->GetRootComponent(),
			NAME_None,
			ReadyVFXOffset,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			false
		);

		if (ActiveReadyVFXComp)
		{
			ApplyScaleToNiagaraComponent(ActiveReadyVFXComp, ReadyVFX, ReadyVFXScale);
		}
	}

	PlayBoostOverlay(CachedCharacter, GetBoostOverlayKey(), BoostOverlaySettings, false);
}

void UMA_BonusProjectileEffect::HideReadyVFX()
{
	if (ActiveReadyVFXComp)
	{
		DeactivateAndDestroyNiagaraComponent(ActiveReadyVFXComp);
	}

	StopBoostOverlay(CachedCharacter, GetBoostOverlayKey());
}

float UMA_BonusProjectileEffect::ComputeDamage(const FMAProjectileInitParams& SourceParams) const
{
	return BaseDamage + SourceParams.Damage * DamageReceiveMultiplier;
}

int32 UMA_BonusProjectileEffect::ComputePierce(const FMAProjectileInitParams& SourceParams) const
{
	return FMath::Max(1, BasePierce + FMath::RoundToInt(static_cast<float>(SourceParams.Pierce) * PierceReceiveMultiplier));
}

float UMA_BonusProjectileEffect::ComputeRange(const FMAProjectileInitParams& SourceParams) const
{
	return FMath::Max(0.f, BaseRange + SourceParams.Range * RangeReceiveMultiplier);
}

float UMA_BonusProjectileEffect::ComputeScale(const FMAProjectileInitParams& SourceParams) const
{
	return FMath::Max(0.1f, BaseScale + SourceParams.Scale * ProjectileScaleReceiveMultiplier);
}

float UMA_BonusProjectileEffect::ComputeProjectileSpeed(const FMAProjectileInitParams& SourceParams) const
{
	return FMath::Max(0.f, BaseProjectileSpeed + SourceParams.ProjectileSpeed * ProjectileSpeedReceiveMultiplier);
}

int32 UMA_BonusProjectileEffect::ComputeProjectileCount(const FMAAdditionalProjectileFireContext& Context) const
{
	return FMath::Max(0, BaseProjectileCount + FMath::RoundToInt(static_cast<float>(Context.SourceProjectileCount) * ProjectileCountReceiveMultiplier));
}

float UMA_BonusProjectileEffect::ComputeSpreadAngle(const FMAAdditionalProjectileFireContext& Context) const
{
	return BaseSpreadAngle + Context.SourceSpreadAngle * SpreadAngleReceiveMultiplier;
}
