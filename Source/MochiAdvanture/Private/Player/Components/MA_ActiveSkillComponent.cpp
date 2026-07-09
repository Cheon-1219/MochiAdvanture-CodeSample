#include "Player/Components/MA_ActiveSkillComponent.h"

#include "GameMode/MA_RunSystemSettings.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_RunSubsystem.h"

UMA_ActiveSkillComponent::UMA_ActiveSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	NormalizeSlotCount();
}

void UMA_ActiveSkillComponent::BeginPlay()
{
	Super::BeginPlay();

	NormalizeSlotCount();
	Character = GetOwnerCharacter();
	PlayerState = GetMAPlayerState();

	if (!Character)
	{
		UE_LOG(LogTemp, Error, TEXT("[ActiveSkillComponent] Character is NULL"));
	}

	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("[ActiveSkillComponent] PlayerState is NULL"));
	}

	for (int32 SlotIndex = 0; SlotIndex < ActiveSkillSlotCount; ++SlotIndex)
	{
		EnsureSkillInstance(SlotIndex);
	}
}

bool UMA_ActiveSkillComponent::TryActivateSkill(int32 SlotIndex, const FMAActiveSkillInputContext& InputContext)
{
	if (!IsValidSlotIndex(SlotIndex))
	{
		return false;
	}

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
	}

	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	EnsureSkillInstance(SlotIndex);

	UMA_ActiveSkill* Skill = Slot.SkillInstance.Get();
	if (!Skill)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	if (Now < Slot.NextReadyTime)
	{
		return false;
	}

	if (!Skill->CanActivate(Character, this, SlotIndex, InputContext))
	{
		return false;
	}

	if (!Skill->Activate(Character, this, SlotIndex, InputContext))
	{
		return false;
	}

	Slot.CurrentCooldownDuration = GetCurrentSkillCooldown(SlotIndex);
	Slot.NextReadyTime = Now + Slot.CurrentCooldownDuration;
	OnActiveSkillCooldownStarted.Broadcast(SlotIndex, Slot.CurrentCooldownDuration, Slot.NextReadyTime);
	return true;
}

bool UMA_ActiveSkillComponent::EquipSkill(int32 SlotIndex, TSubclassOf<UMA_ActiveSkill> SkillClass, TSubclassOf<UMA_ActiveSkill>& OutPreviousSkillClass)
{
	int32 PreviousSkillLevel = 1;
	return EquipSkillWithLevel(SlotIndex, SkillClass, 1, OutPreviousSkillClass, PreviousSkillLevel);
}

bool UMA_ActiveSkillComponent::EquipSkillWithLevel(
	int32 SlotIndex,
	TSubclassOf<UMA_ActiveSkill> SkillClass,
	int32 SkillLevel,
	TSubclassOf<UMA_ActiveSkill>& OutPreviousSkillClass,
	int32& OutPreviousSkillLevel)
{
	OutPreviousSkillClass = nullptr;
	OutPreviousSkillLevel = 1;

	if (!IsValidSlotIndex(SlotIndex))
	{
		return false;
	}

	if (SkillClass && SkillClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return false;
	}

	const TSubclassOf<UMA_ActiveSkill> PreviousSkillClass = SkillSlots[SlotIndex].SkillClass;
	const int32 PreviousSkillLevel = FMath::Max(1, SkillSlots[SlotIndex].SkillLevel);
	if (SkillClass && PreviousSkillClass != SkillClass && HasSkill(SkillClass))
	{
		return false;
	}

	OutPreviousSkillClass = PreviousSkillClass;
	OutPreviousSkillLevel = PreviousSkillLevel;
	if (PreviousSkillClass == SkillClass)
	{
		SkillSlots[SlotIndex].SkillLevel = FMath::Max(1, SkillLevel);
		EnsureSkillInstance(SlotIndex);
		return true;
	}

	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	Slot.SkillClass = SkillClass;
	Slot.SkillInstance = nullptr;
	Slot.SkillLevel = FMath::Max(1, SkillLevel);
	Slot.NextReadyTime = 0.f;
	Slot.CurrentCooldownDuration = 0.f;

	EnsureSkillInstance(SlotIndex);
	OnActiveSkillSlotChanged.Broadcast(SlotIndex, Slot.SkillInstance.Get());
	return true;
}

bool UMA_ActiveSkillComponent::EquipSkillToFirstEmptySlot(TSubclassOf<UMA_ActiveSkill> SkillClass)
{
	return EquipSkillToFirstEmptySlotWithLevel(SkillClass, 1);
}

bool UMA_ActiveSkillComponent::EquipSkillToFirstEmptySlotWithLevel(TSubclassOf<UMA_ActiveSkill> SkillClass, int32 SkillLevel)
{
	if (!SkillClass || HasSkill(SkillClass))
	{
		return false;
	}

	const int32 EmptySlotIndex = FindFirstEmptySlot();
	if (EmptySlotIndex == INDEX_NONE)
	{
		return false;
	}

	TSubclassOf<UMA_ActiveSkill> PreviousSkillClass;
	int32 PreviousSkillLevel = 1;
	return EquipSkillWithLevel(EmptySlotIndex, SkillClass, SkillLevel, PreviousSkillClass, PreviousSkillLevel);
}

bool UMA_ActiveSkillComponent::HasSkill(TSubclassOf<UMA_ActiveSkill> SkillClass) const
{
	return FindSlotWithSkill(SkillClass) != INDEX_NONE;
}

int32 UMA_ActiveSkillComponent::FindSlotWithSkill(TSubclassOf<UMA_ActiveSkill> SkillClass) const
{
	if (!SkillClass)
	{
		return INDEX_NONE;
	}

	for (int32 SlotIndex = 0; SlotIndex < SkillSlots.Num(); ++SlotIndex)
	{
		if (SkillSlots[SlotIndex].SkillClass == SkillClass)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

bool UMA_ActiveSkillComponent::AddSkillLevelsByClass(TSubclassOf<UMA_ActiveSkill> SkillClass, int32 LevelDelta)
{
	const int32 SlotIndex = FindSlotWithSkill(SkillClass);
	if (!IsValidSlotIndex(SlotIndex) || LevelDelta <= 0)
	{
		return false;
	}

	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	Slot.SkillLevel = FMath::Max(1, Slot.SkillLevel) + LevelDelta;
	EnsureSkillInstance(SlotIndex);
	OnActiveSkillSlotChanged.Broadcast(SlotIndex, Slot.SkillInstance.Get());
	return true;
}

bool UMA_ActiveSkillComponent::IsSlotEmpty(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) && !SkillSlots[SlotIndex].SkillClass;
}

int32 UMA_ActiveSkillComponent::FindFirstEmptySlot() const
{
	for (int32 SlotIndex = 0; SlotIndex < SkillSlots.Num(); ++SlotIndex)
	{
		if (!SkillSlots[SlotIndex].SkillClass)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

UMA_ActiveSkill* UMA_ActiveSkillComponent::GetSkillInSlot(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) ? SkillSlots[SlotIndex].SkillInstance.Get() : nullptr;
}

TSubclassOf<UMA_ActiveSkill> UMA_ActiveSkillComponent::GetSkillClassInSlot(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) ? SkillSlots[SlotIndex].SkillClass : nullptr;
}

int32 UMA_ActiveSkillComponent::GetSkillLevelInSlot(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) && SkillSlots[SlotIndex].SkillClass
		? FMath::Max(1, SkillSlots[SlotIndex].SkillLevel)
		: 1;
}

bool UMA_ActiveSkillComponent::UpgradeSkillInSlot(int32 SlotIndex)
{
	if (!IsValidSlotIndex(SlotIndex) || !SkillSlots[SlotIndex].SkillClass)
	{
		return false;
	}

	UGameInstance* GameInstance = GetOwner() ? GetOwner()->GetGameInstance() : nullptr;
	UMA_RunSubsystem* RunSubsystem = GameInstance ? GameInstance->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	if (!RunSubsystem)
	{
		return false;
	}

	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	const int32 CurrentLevel = FMath::Max(1, Slot.SkillLevel);
	const int32 UpgradeCost = GetUpgradeCostForLevel(CurrentLevel);
	if (UpgradeCost <= 0 || !RunSubsystem->SpendSouls(UpgradeCost))
	{
		return false;
	}

	Slot.SkillLevel = CurrentLevel + 1;
	EnsureSkillInstance(SlotIndex);
	OnActiveSkillSlotChanged.Broadcast(SlotIndex, Slot.SkillInstance.Get());
	return true;
}

float UMA_ActiveSkillComponent::GetRemainingCooldown(int32 SlotIndex) const
{
	if (!IsValidSlotIndex(SlotIndex))
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	return FMath::Max(0.f, SkillSlots[SlotIndex].NextReadyTime - Now);
}

float UMA_ActiveSkillComponent::GetCurrentCooldownDuration(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) ? SkillSlots[SlotIndex].CurrentCooldownDuration : 0.f;
}

float UMA_ActiveSkillComponent::GetCooldownPercent(int32 SlotIndex) const
{
	if (!IsValidSlotIndex(SlotIndex))
	{
		return 0.f;
	}

	const float CooldownDuration = SkillSlots[SlotIndex].CurrentCooldownDuration;
	if (CooldownDuration <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}

	return FMath::Clamp(GetRemainingCooldown(SlotIndex) / CooldownDuration, 0.f, 1.f);
}

bool UMA_ActiveSkillComponent::ResetSkillCooldown(int32 SlotIndex)
{
	if (!IsValidSlotIndex(SlotIndex) || !SkillSlots[SlotIndex].SkillClass)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	Slot.NextReadyTime = Now;
	Slot.CurrentCooldownDuration = 0.f;
	return true;
}

TSoftObjectPtr<UTexture2D> UMA_ActiveSkillComponent::GetSkillIcon(int32 SlotIndex) const
{
	const UMA_ActiveSkill* Skill = GetSkillInSlot(SlotIndex);
	return Skill ? Skill->GetIconImage() : TSoftObjectPtr<UTexture2D>();
}

int32 UMA_ActiveSkillComponent::GetUpgradeCostForLevel(int32 CurrentLevel)
{
	const int32 ClampedLevel = FMath::Max(1, CurrentLevel);
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const int32 BaseCost = Settings ? FMath::Max(0, Settings->ActiveSkillUpgradeBaseCost) : 10;
	const int32 CostPerLevel = Settings ? FMath::Max(0, Settings->ActiveSkillUpgradeCostPerLevel) : 10;
	return BaseCost + CostPerLevel * (ClampedLevel - 1);
}

int32 UMA_ActiveSkillComponent::GetInvestedSoulForLevel(int32 SkillLevel)
{
	const int32 ClampedLevel = FMath::Max(1, SkillLevel);
	int32 TotalCost = 0;
	for (int32 CurrentLevel = 1; CurrentLevel < ClampedLevel; ++CurrentLevel)
	{
		TotalCost += GetUpgradeCostForLevel(CurrentLevel);
	}
	return TotalCost;
}

int32 UMA_ActiveSkillComponent::GetRefundSoulForLevel(int32 SkillLevel)
{
	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const float RefundRatio = Settings ? FMath::Clamp(Settings->ActiveSkillRefundRatio, 0.f, 1.f) : 0.5f;
	return FMath::FloorToInt(GetInvestedSoulForLevel(SkillLevel) * RefundRatio);
}

AMA_CharacterBase* UMA_ActiveSkillComponent::GetOwnerCharacter() const
{
	return Cast<AMA_CharacterBase>(GetOwner());
}

AMA_PlayerStateBase* UMA_ActiveSkillComponent::GetMAPlayerState() const
{
	const AMA_CharacterBase* OwnerCharacter = GetOwner<AMA_CharacterBase>();
	return OwnerCharacter ? OwnerCharacter->GetMAPlayerState() : nullptr;
}

bool UMA_ActiveSkillComponent::IsValidSlotIndex(int32 SlotIndex) const
{
	return SkillSlots.IsValidIndex(SlotIndex) && SlotIndex < ActiveSkillSlotCount;
}

void UMA_ActiveSkillComponent::NormalizeSlotCount()
{
	SkillSlots.SetNum(ActiveSkillSlotCount);
}

void UMA_ActiveSkillComponent::EnsureSkillInstance(int32 SlotIndex)
{
	if (!IsValidSlotIndex(SlotIndex))
	{
		return;
	}

	FMAActiveSkillSlot& Slot = SkillSlots[SlotIndex];
	if (!Slot.SkillClass)
	{
		Slot.SkillInstance = nullptr;
		Slot.SkillLevel = 1;
		return;
	}

	if (Slot.SkillInstance && Slot.SkillInstance->GetClass() == Slot.SkillClass)
	{
		return;
	}

	Slot.SkillInstance = NewObject<UMA_ActiveSkill>(this, Slot.SkillClass);
}

float UMA_ActiveSkillComponent::GetCurrentSkillCooldown(int32 SlotIndex) const
{
	const UMA_ActiveSkill* Skill = GetSkillInSlot(SlotIndex);
	if (!Skill)
	{
		return 0.f;
	}

	const float BaseCooldown = FMath::Max(0.f, Skill->GetBaseCooldown());
	if (BaseCooldown <= 0.f)
	{
		return 0.f;
	}

	const AMA_PlayerStateBase* PS = PlayerState ? PlayerState.Get() : GetMAPlayerState();
	const float CooldownEfficiency = PS ? FMath::Max(PS->GetFinalStats().SkillCooldown, KINDA_SMALL_NUMBER) : 1.f;
	const float LevelCooldownMultiplier = Skill->GetLevelCooldownMultiplier(GetSkillLevelInSlot(SlotIndex));
	return BaseCooldown * LevelCooldownMultiplier / CooldownEfficiency;
}
