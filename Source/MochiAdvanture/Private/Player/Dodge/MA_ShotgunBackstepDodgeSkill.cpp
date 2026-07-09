#include "Player/Dodge/MA_ShotgunBackstepDodgeSkill.h"

#include "Player/Components/MA_CombatComponent.h"
#include "Player/MA_CharacterBase.h"

bool UMA_ShotgunBackstepDodgeSkill::Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext)
{
	if (!CanActivate(Character, DodgeComponent, InputContext))
	{
		return false;
	}

	const FVector BackstepDir = ResolveBackstepDirection(Character, InputContext);
	if (BackstepDir.IsNearlyZero())
	{
		return false;
	}

	const float DistanceScale = ComputeMaxSpeedDistanceScale(Character);
	const float Distance = BackstepDistanceAtBaseSpeed * DistanceScale;
	const float Duration = FMath::Max(BackstepDuration, KINDA_SMALL_NUMBER);
	const FVector LaunchVelocity = BackstepDir * (Distance / Duration);

	PlayDodgeSkillSFX(Character);
	Character->LaunchCharacter(LaunchVelocity, true, false);

	if (Montage)
	{
		Character->PlayAnimMontage(Montage, 1.f);
	}

	FireShotgunProjectile(Character, InputContext);

	return true;
}

FVector UMA_ShotgunBackstepDodgeSkill::ResolveBackstepDirection(const AMA_CharacterBase* Character,
	const FMADodgeInputContext& InputContext) const
{
	if (!Character)
	{
		return FVector::ZeroVector;
	}

	if (InputContext.bHasAimWorldLocation)
	{
		FVector AwayFromAim = Character->GetActorLocation() - InputContext.AimWorldLocation;
		AwayFromAim.Z = 0.f;
		if (!AwayFromAim.IsNearlyZero())
		{
			return AwayFromAim.GetSafeNormal();
		}
	}

	if (InputContext.bHasMoveWorldDir)
	{
		FVector BackwardFromMove = -InputContext.MoveWorldDir;
		BackwardFromMove.Z = 0.f;
		if (!BackwardFromMove.IsNearlyZero())
		{
			return BackwardFromMove.GetSafeNormal();
		}
	}

	FVector Backward = -Character->GetActorForwardVector();
	Backward.Z = 0.f;
	return Backward.GetSafeNormal();
}

void UMA_ShotgunBackstepDodgeSkill::FireShotgunProjectile(AMA_CharacterBase* Character, const FMADodgeInputContext& InputContext) const
{
	if (!Character)
	{
		return;
	}

	UMA_CombatComponent* CombatComponent = Character->GetMACombatComponent();
	if (!CombatComponent)
	{
		return;
	}

	FMASkillProjectileFireParams FireParams;
	FireParams.ProjectileClass = ProjectileClass;
	FireParams.MuzzleSocketName = MuzzleSocketName;
	FireParams.AimWorldLocation = InputContext.bHasAimWorldLocation
		? InputContext.AimWorldLocation
		: Character->GetIntersection();
	FireParams.bUseAimWorldLocation = !FireParams.AimWorldLocation.IsNearlyZero();
	FireParams.ProjectileCount = ProjectileCount;
	FireParams.SpreadAngle = SpreadAngle;
	FireParams.DamageMultiplier = DamageMultiplier;
	FireParams.ProjectileSpeedMultiplier = ProjectileSpeedMultiplier;
	FireParams.RangeMultiplier = RangeMultiplier;
	FireParams.ProjectileScaleMultiplier = ProjectileScaleMultiplier;
	FireParams.PierceAdd = PierceAdd;
	FireParams.bIncludeProjectileEffects = bIncludeProjectileEffects;

	CombatComponent->FireSkillProjectile(FireParams);
}
