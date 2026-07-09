#include "Player/Dodge/MA_RollDodgeSkill.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_PlayerMovementComponent.h"

bool UMA_RollDodgeSkill::CanActivate(const AMA_CharacterBase* Character, const UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext) const
{
	return Super::CanActivate(Character, DodgeComponent, InputContext)
		&& InputContext.bHasMoveWorldDir
		&& !InputContext.MoveWorldDir.IsNearlyZero();
}

bool UMA_RollDodgeSkill::Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext)
{
	if (!CanActivate(Character, DodgeComponent, InputContext))
	{
		return false;
	}

	FVector DodgeWorldDir = InputContext.MoveWorldDir;
	DodgeWorldDir.Z = 0.f;
	if (DodgeWorldDir.IsNearlyZero())
	{
		return false;
	}

	const EDodgeDirection Direction = ComputeDodgeDirection(Character, DodgeWorldDir);
	UAnimMontage* Montage = FindDodgeMontage(Direction);
	if (!Montage)
	{
		return false;
	}

	if (UMA_PlayerMovementComponent* MoveComp = Character->GetMAMovementComponent())
	{
		MoveComp->DodgeWorldDir = DodgeWorldDir.GetSafeNormal2D();
	}

	constexpr float PlayRate = 1.f;
	PlayDodgeSkillSFX(Character);
	if (Character->PlayAnimMontage(Montage, PlayRate) > 0.f)
	{
		return true;
	}

	if (UMA_PlayerMovementComponent* MoveComp = Character->GetMAMovementComponent())
	{
		MoveComp->DodgeWorldDir = FVector::ZeroVector;
	}
	return false;
}

EDodgeDirection UMA_RollDodgeSkill::ComputeDodgeDirection(const AMA_CharacterBase* Character, FVector DodgeWorldDir) const
{
	DodgeWorldDir.Normalize();

	const FVector Forward = Character ? Character->GetActorForwardVector() : FVector::ForwardVector;
	const FVector Right   = Character ? Character->GetActorRightVector() : FVector::RightVector;

	const float ForwardDot = FVector::DotProduct(DodgeWorldDir, Forward);
	const float RightDot   = FVector::DotProduct(DodgeWorldDir, Right);
	const float AngleDeg   = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));
	const int32 Sector     = FMath::RoundToInt(AngleDeg / 45.f);

	switch (((Sector % 8) + 8) % 8)
	{
	case 0: return EDodgeDirection::Forward;
	case 1: return EDodgeDirection::ForwardRight;
	case 2: return EDodgeDirection::Right;
	case 3: return EDodgeDirection::BackwardRight;
	case 4: return EDodgeDirection::Backward;
	case 5: return EDodgeDirection::BackwardLeft;
	case 6: return EDodgeDirection::Left;
	case 7: return EDodgeDirection::ForwardLeft;
	default: return EDodgeDirection::Forward;
	}
}

UAnimMontage* UMA_RollDodgeSkill::FindDodgeMontage(EDodgeDirection Direction) const
{
	if (const TObjectPtr<UAnimMontage>* Found = DodgeMontages.Find(Direction))
	{
		return Found->Get();
	}

	return nullptr;
}
