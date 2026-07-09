#include "Player/Components/MA_DodgeComponent.h"

#include "GameplayTagContainer.h"
#include "Player/Data/MA_DodgeSkillDataAsset.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "Player/Dodge/MA_RollDodgeSkill.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"

UMA_DodgeComponent::UMA_DodgeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	FallbackRollSkillClass = UMA_RollDodgeSkill::StaticClass();
}

void UMA_DodgeComponent::BeginPlay()
{
	Super::BeginPlay();

	Character = GetOwnerCharacter();
	PlayerState = GetMAPlayerState();

	if (!Character)
	{
		UE_LOG(LogTemp, Error, TEXT("[DodgeComponent] Character is NULL"));
	}

	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("[DodgeComponent] PlayerState is NULL"));
	}

	BindDelegates();
	ResolveDodgeSkillFromTags();
}

void UMA_DodgeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PlayerState)
	{
		PlayerState->OnPersistentTagsChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

bool UMA_DodgeComponent::TryStartDodge(const FMADodgeInputContext& InputContext)
{
	if (!Character)
	{
		Character = GetOwnerCharacter();
	}

	if (!Character)
	{
		return false;
	}

	if (!PlayerState)
	{
		PlayerState = GetMAPlayerState();
		if (PlayerState)
		{
			BindDelegates();
			ResolveDodgeSkillFromTags();
		}
	}

	static const FGameplayTag CantDodgeTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantDodge"));
	if (Character->HasEffectiveTag(CantDodgeTag))
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	if (Now < NextDodgeReadyTime)
	{
		return false;
	}

	if (!CurrentDodgeSkill)
	{
		ResolveDodgeSkillFromTags();
	}

	if (!CurrentDodgeSkill || !CurrentDodgeSkill->CanActivate(Character, this, InputContext))
	{
		return false;
	}

	if (!CurrentDodgeSkill->Activate(Character, this, InputContext))
	{
		return false;
	}

	CurrentCooldownDuration = GetCurrentDodgeCooldown();
	NextDodgeReadyTime = Now + CurrentCooldownDuration;
	Character->OnDodgeStarted.Broadcast();
	OnDodgeCooldownStarted.Broadcast(CurrentCooldownDuration, NextDodgeReadyTime);
	return true;
}

float UMA_DodgeComponent::GetRemainingCooldown() const
{
	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	return FMath::Max(0.f, NextDodgeReadyTime - Now);
}

float UMA_DodgeComponent::GetCooldownPercent() const
{
	if (CurrentCooldownDuration <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	return FMath::Clamp(GetRemainingCooldown() / CurrentCooldownDuration, 0.f, 1.f);
}

TSoftObjectPtr<UTexture2D> UMA_DodgeComponent::GetCurrentSkillIcon() const
{
	return CurrentDodgeSkill ? CurrentDodgeSkill->GetIconImage() : TSoftObjectPtr<UTexture2D>();
}

AMA_PlayerStateBase* UMA_DodgeComponent::GetMAPlayerState() const
{
	const AMA_CharacterBase* OwnerCharacter = GetOwner<AMA_CharacterBase>();
	return OwnerCharacter ? OwnerCharacter->GetMAPlayerState() : nullptr;
}

AMA_CharacterBase* UMA_DodgeComponent::GetOwnerCharacter() const
{
	return Cast<AMA_CharacterBase>(GetOwner());
}

void UMA_DodgeComponent::BindDelegates()
{
	if (!PlayerState)
	{
		return;
	}

	PlayerState->OnPersistentTagsChanged.RemoveAll(this);
	PlayerState->OnPersistentTagsChanged.AddUObject(this, &UMA_DodgeComponent::ResolveDodgeSkillFromTags);
}

void UMA_DodgeComponent::ResolveDodgeSkillFromTags(const FGameplayTag InTag, bool bAdded)
{
	if (!PlayerState)
	{
		PlayerState = GetMAPlayerState();
	}

	TSubclassOf<UMA_DodgeSkill> SkillClass = ResolveDodgeSkillClassFromData();
	if (!SkillClass)
	{
		SkillClass = ResolveFallbackDodgeSkillClass();
	}

	EnsureDodgeSkillInstance(SkillClass);
}

TSubclassOf<UMA_DodgeSkill> UMA_DodgeComponent::ResolveDodgeSkillClassFromData() const
{
	if (!PlayerState || !DodgeSkillData)
	{
		return nullptr;
	}

	int32 BestPriority = TNumericLimits<int32>::Lowest();
	TSubclassOf<UMA_DodgeSkill> BestClass = nullptr;

	for (const FMADodgeSkillEntry& Entry : DodgeSkillData->Entries)
	{
		if (!Entry.SkillClass || !PlayerState->HasAllPersistentTags(Entry.RequiredTags))
		{
			continue;
		}

		if (Entry.Priority > BestPriority)
		{
			BestPriority = Entry.Priority;
			BestClass = Entry.SkillClass;
		}
	}

	return BestClass;
}

TSubclassOf<UMA_DodgeSkill> UMA_DodgeComponent::ResolveFallbackDodgeSkillClass() const
{
	return FallbackRollSkillClass;
}

void UMA_DodgeComponent::EnsureDodgeSkillInstance(TSubclassOf<UMA_DodgeSkill> SkillClass)
{
	if (!SkillClass)
	{
		CurrentDodgeSkill = nullptr;
		CurrentDodgeSkillClass = nullptr;
		return;
	}

	if (CurrentDodgeSkill && CurrentDodgeSkillClass == SkillClass)
	{
		return;
	}

	CurrentDodgeSkill = NewObject<UMA_DodgeSkill>(this, SkillClass);
	CurrentDodgeSkillClass = SkillClass;
	OnDodgeSkillChanged.Broadcast(CurrentDodgeSkill);
}

float UMA_DodgeComponent::GetCurrentDodgeCooldown() const
{
	if (!CurrentDodgeSkill)
	{
		return 0.f;
	}

	const float BaseCooldown = FMath::Max(0.f, CurrentDodgeSkill->GetBaseCooldown());
	if (BaseCooldown <= 0.f)
	{
		return 0.f;
	}

	const AMA_PlayerStateBase* PS = PlayerState ? PlayerState.Get() : GetMAPlayerState();
	const float CooldownEfficiency = PS ? FMath::Max(PS->GetFinalStats().SkillCooldown, KINDA_SMALL_NUMBER) : 1.f;
	return BaseCooldown / CooldownEfficiency;
}
