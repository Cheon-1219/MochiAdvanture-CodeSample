#include "Player/Passive/Effects/MA_RoomEntryStatModifierEffect.h"

#include "GameMode/MA_RunGameMode.h"
#include "Player/MA_CharacterBase.h"
#include "TimerManager.h"

namespace
{
	enum class ERoomEntryStatField
	{
		MaxHealth,
		Damage,
		AttackSpeed,
		SkillCooldown,
		ProjectileSpeed,
		Range,
		ProjectileCount,
		SpreadAngle,
		MaxSpeed,
		ProjectileScale,
		Pierce
	};

	struct FRoomEntryStatCandidate
	{
		ERoomEntryStatField Field;
		FText DisplayName;
		float Amount = 0.f;
		bool bInteger = false;
	};

	bool HasFloatValue(float Value)
	{
		return !FMath::IsNearlyZero(Value);
	}

	void AddFloatCandidate(TArray<FRoomEntryStatCandidate>& Candidates, ERoomEntryStatField Field, const TCHAR* DisplayName, float Amount)
	{
		if (HasFloatValue(Amount))
		{
			Candidates.Add({ Field, FText::FromString(FString(DisplayName)), Amount, false });
		}
	}

	void AddIntegerCandidate(TArray<FRoomEntryStatCandidate>& Candidates, ERoomEntryStatField Field, const TCHAR* DisplayName, int32 Amount)
	{
		if (Amount != 0)
		{
			Candidates.Add({ Field, FText::FromString(FString(DisplayName)), static_cast<float>(Amount), true });
		}
	}

	TArray<FRoomEntryStatCandidate> BuildStatCandidates(const FMAStatModifier& Modifier)
	{
		TArray<FRoomEntryStatCandidate> Candidates;
		Candidates.Reserve(11);

		AddFloatCandidate(Candidates, ERoomEntryStatField::MaxHealth, TEXT("Max Health"), Modifier.MaxHealthAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::Damage, TEXT("Damage"), Modifier.DamageAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::AttackSpeed, TEXT("Attack Speed"), Modifier.AttackSpeedAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::SkillCooldown, TEXT("Skill Cooldown"), Modifier.SkillCooldownAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::ProjectileSpeed, TEXT("Projectile Speed"), Modifier.ProjectileSpeedAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::Range, TEXT("Range"), Modifier.RangeAdd);
		AddIntegerCandidate(Candidates, ERoomEntryStatField::ProjectileCount, TEXT("Projectile Count"), Modifier.ProjectileCountAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::SpreadAngle, TEXT("Spread Angle"), Modifier.SpreadAngleAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::MaxSpeed, TEXT("Move Speed"), Modifier.MaxSpeedAdd);
		AddFloatCandidate(Candidates, ERoomEntryStatField::ProjectileScale, TEXT("Projectile Scale"), Modifier.ProjectileScaleAdd);
		AddIntegerCandidate(Candidates, ERoomEntryStatField::Pierce, TEXT("Pierce"), Modifier.PierceAdd);

		return Candidates;
	}

	void SetSelectedModifier(FMAStatModifier& OutModifier, const FRoomEntryStatCandidate& Candidate)
	{
		switch (Candidate.Field)
		{
		case ERoomEntryStatField::MaxHealth:
			OutModifier.MaxHealthAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::Damage:
			OutModifier.DamageAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::AttackSpeed:
			OutModifier.AttackSpeedAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::SkillCooldown:
			OutModifier.SkillCooldownAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::ProjectileSpeed:
			OutModifier.ProjectileSpeedAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::Range:
			OutModifier.RangeAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::ProjectileCount:
			OutModifier.ProjectileCountAdd = FMath::RoundToInt(Candidate.Amount);
			break;
		case ERoomEntryStatField::SpreadAngle:
			OutModifier.SpreadAngleAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::MaxSpeed:
			OutModifier.MaxSpeedAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::ProjectileScale:
			OutModifier.ProjectileScaleAdd = Candidate.Amount;
			break;
		case ERoomEntryStatField::Pierce:
			OutModifier.PierceAdd = FMath::RoundToInt(Candidate.Amount);
			break;
		default:
			break;
		}
	}

	void AddStatModifierValues(FMAStatModifier& Target, const FMAStatModifier& Source)
	{
		Target.MaxHealthAdd += Source.MaxHealthAdd;
		Target.DamageAdd += Source.DamageAdd;
		Target.AttackSpeedAdd += Source.AttackSpeedAdd;
		Target.SkillCooldownAdd += Source.SkillCooldownAdd;
		Target.ProjectileSpeedAdd += Source.ProjectileSpeedAdd;
		Target.RangeAdd += Source.RangeAdd;
		Target.ProjectileCountAdd += Source.ProjectileCountAdd;
		Target.SpreadAngleAdd += Source.SpreadAngleAdd;
		Target.MaxSpeedAdd += Source.MaxSpeedAdd;
		Target.ProjectileScaleAdd += Source.ProjectileScaleAdd;
		Target.PierceAdd += Source.PierceAdd;
	}

	FText BuildMessageText(const FRoomEntryStatCandidate& Candidate)
	{
		const FString AmountText = Candidate.bInteger
			? FString::Printf(TEXT("%+d"), FMath::RoundToInt(Candidate.Amount))
			: FString::Printf(TEXT("%+.2f"), Candidate.Amount);

		return FText::Format(
			FText::FromString(TEXT("{0} {1}")),
			Candidate.DisplayName,
			FText::FromString(AmountText)
		);
	}
}

void UMA_RoomEntryStatModifierEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character)
	{
		return;
	}

	CachedCharacter = Character;
	if (UWorld* World = Character->GetWorld())
	{
		CachedRunGameMode = Cast<AMA_RunGameMode>(World->GetAuthGameMode());
	}

	if (CachedRunGameMode)
	{
		CachedRunGameMode->OnRoomTransitionFinished.RemoveDynamic(this, &UMA_RoomEntryStatModifierEffect::HandleRoomTransitionFinished);
		CachedRunGameMode->OnRoomTransitionFinished.AddDynamic(this, &UMA_RoomEntryStatModifierEffect::HandleRoomTransitionFinished);
	}
}

void UMA_RoomEntryStatModifierEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);

	if (CachedRunGameMode)
	{
		CachedRunGameMode->OnRoomTransitionFinished.RemoveDynamic(this, &UMA_RoomEntryStatModifierEffect::HandleRoomTransitionFinished);
	}

	if (CachedCharacter)
	{
		if (UWorld* World = CachedCharacter->GetWorld())
		{
			World->GetTimerManager().ClearTimer(RoomEntryApplyTimerHandle);
		}
	}

	CachedRunGameMode = nullptr;
	CachedCharacter = nullptr;
}

void UMA_RoomEntryStatModifierEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);

	const UMA_RoomEntryStatModifierEffect* Other = Cast<UMA_RoomEntryStatModifierEffect>(Stack);
	if (!Other)
	{
		return;
	}

	AddStatModifierValues(StatModifierCandidates, Other->StatModifierCandidates);
	MessageColor = Other->MessageColor;
}

void UMA_RoomEntryStatModifierEffect::HandleRoomTransitionFinished(FName LoadedLevelName)
{
	(void)LoadedLevelName;
	if (!CachedCharacter)
	{
		return;
	}

	if (UWorld* World = CachedCharacter->GetWorld())
	{
		World->GetTimerManager().ClearTimer(RoomEntryApplyTimerHandle);
		World->GetTimerManager().SetTimer(
			RoomEntryApplyTimerHandle,
			this,
			&UMA_RoomEntryStatModifierEffect::ApplyRandomStatModifier,
			1.f,
			false
		);
	}
}

void UMA_RoomEntryStatModifierEffect::ApplyRandomStatModifier()
{
	if (!CachedCharacter)
	{
		return;
	}

	AMA_PlayerStateBase* PlayerState = CachedCharacter->GetMAPlayerState();
	if (!PlayerState)
	{
		return;
	}

	const TArray<FRoomEntryStatCandidate> Candidates = BuildStatCandidates(StatModifierCandidates);
	if (Candidates.IsEmpty())
	{
		return;
	}

	const FRoomEntryStatCandidate& Selected = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];

	FMAStatModifier SelectedModifier;
	SetSelectedModifier(SelectedModifier, Selected);
	PlayerState->AddStatModifier(SelectedModifier);

	const FText Message = BuildMessageText(Selected);
	CachedCharacter->ShowPlayerMessage(Message, MessageColor);
}
