#include "Contents/MA_ActiveSkillUpgradeNPC.h"

#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

namespace
{
	const FName UpgradeSlot1ChoiceId(TEXT("UpgradeActiveSkillSlot1"));
	const FName UpgradeSlot2ChoiceId(TEXT("UpgradeActiveSkillSlot2"));
}

AMA_ActiveSkillUpgradeNPC::AMA_ActiveSkillUpgradeNPC()
{
	NPCDisplayName = FText::FromString(TEXT("Skill Mentor"));
	NPCDescription = FText::FromString(TEXT("Upgrade active skills with Soul."));
	BodyTextFormat = FText::FromString(TEXT("Choose an Active Skill to upgrade.\nSoul: {0}"));
	UpgradeChoiceTextFormat = FText::FromString(TEXT("Slot {0}: {1} Lv.{2} -> Lv.{3}"));
	UpgradeChoiceDescriptionFormat = FText::FromString(TEXT("Cost: {0} Soul\nOwned: {1}"));
	EmptySlotChoiceTextFormat = FText::FromString(TEXT("Slot {0}: Empty"));
	EmptySlotDescription = FText::FromString(TEXT("Equip an Active Skill before upgrading this slot."));
	NoActiveSkillsBodyText = FText::FromString(TEXT("You have no Active Skills to upgrade."));
}

FText AMA_ActiveSkillUpgradeNPC::GetNPCBodyText_Implementation() const
{
	if (!HasAnyActiveSkill())
	{
		return NoActiveSkillsBodyText.IsEmpty()
			? Super::GetNPCBodyText_Implementation()
			: NoActiveSkillsBodyText;
	}

	return FText::Format(
		BodyTextFormat.IsEmpty() ? FText::FromString(TEXT("Soul: {0}")) : BodyTextFormat,
		FText::AsNumber(GetSoulCount()));
}

TArray<FMA_NPCChoice> AMA_ActiveSkillUpgradeNPC::GetNPCChoices_Implementation()
{
	TArray<FMA_NPCChoice> Choices;
	Choices.Reserve(UMA_ActiveSkillComponent::ActiveSkillSlotCount);
	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		Choices.Add(BuildUpgradeChoice(SlotIndex));
	}
	return Choices;
}

void AMA_ActiveSkillUpgradeNPC::HandleNPCChoiceSelected_Implementation(FName ChoiceId, int32 ChoiceIndex)
{
	const int32 SlotIndex = GetSlotIndexForChoice(ChoiceId, ChoiceIndex);
	if (SlotIndex == INDEX_NONE || !CanUpgradeSlot(SlotIndex))
	{
		return;
	}

	if (UMA_ActiveSkillComponent* ActiveSkillComponent = GetActiveSkillComponent())
	{
		ActiveSkillComponent->UpgradeSkillInSlot(SlotIndex);
	}
}

bool AMA_ActiveSkillUpgradeNPC::CanUseNPCChoice(FName ChoiceId, int32 ChoiceIndex) const
{
	const int32 SlotIndex = GetSlotIndexForChoice(ChoiceId, ChoiceIndex);
	return SlotIndex != INDEX_NONE && CanUpgradeSlot(SlotIndex);
}

FMA_NPCChoice AMA_ActiveSkillUpgradeNPC::BuildUpgradeChoice(int32 SlotIndex) const
{
	FMA_NPCChoice Choice;
	Choice.ChoiceId = SlotIndex == 0 ? UpgradeSlot1ChoiceId : UpgradeSlot2ChoiceId;
	Choice.bCloseAfterSelected = false;

	const UMA_ActiveSkillComponent* ActiveSkillComponent = GetActiveSkillComponent();
	if (!ActiveSkillComponent || ActiveSkillComponent->IsSlotEmpty(SlotIndex))
	{
		Choice.ChoiceText = FText::Format(
			EmptySlotChoiceTextFormat.IsEmpty() ? FText::FromString(TEXT("Slot {0}: Empty")) : EmptySlotChoiceTextFormat,
			FText::AsNumber(SlotIndex + 1));
		Choice.ChoiceDescription = EmptySlotDescription;
		Choice.bEnabled = false;
		return Choice;
	}

	const int32 CurrentLevel = ActiveSkillComponent->GetSkillLevelInSlot(SlotIndex);
	const int32 Cost = UMA_ActiveSkillComponent::GetUpgradeCostForLevel(CurrentLevel);
	const FText SkillName = GetSkillDisplayName(ActiveSkillComponent, SlotIndex);

	Choice.ChoiceText = FText::Format(
		UpgradeChoiceTextFormat.IsEmpty() ? FText::FromString(TEXT("Slot {0}: {1} Lv.{2} -> Lv.{3}")) : UpgradeChoiceTextFormat,
		FText::AsNumber(SlotIndex + 1),
		SkillName,
		FText::AsNumber(CurrentLevel),
		FText::AsNumber(CurrentLevel + 1));
	Choice.ChoiceDescription = FText::Format(
		UpgradeChoiceDescriptionFormat.IsEmpty() ? FText::FromString(TEXT("Cost: {0} Soul\nOwned: {1}")) : UpgradeChoiceDescriptionFormat,
		FText::AsNumber(Cost),
		FText::AsNumber(GetSoulCount()));
	Choice.bEnabled = CanUpgradeSlot(SlotIndex);
	return Choice;
}

bool AMA_ActiveSkillUpgradeNPC::CanUpgradeSlot(int32 SlotIndex, int32* OutCost) const
{
	const UMA_ActiveSkillComponent* ActiveSkillComponent = GetActiveSkillComponent();
	if (!ActiveSkillComponent || ActiveSkillComponent->IsSlotEmpty(SlotIndex))
	{
		if (OutCost)
		{
			*OutCost = 0;
		}
		return false;
	}

	const int32 CurrentLevel = ActiveSkillComponent->GetSkillLevelInSlot(SlotIndex);
	const int32 Cost = UMA_ActiveSkillComponent::GetUpgradeCostForLevel(CurrentLevel);
	if (OutCost)
	{
		*OutCost = Cost;
	}

	return Cost > 0 && GetSoulCount() >= Cost;
}

int32 AMA_ActiveSkillUpgradeNPC::GetSoulCount() const
{
	const AMA_CharacterBase* Player = GetInteractingPlayer();
	if (!Player)
	{
		return 0;
	}

	if (UGameInstance* GI = Player->GetGameInstance())
	{
		if (const UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
		{
			return RunSubsystem->GetTotalSouls();
		}
	}

	return 0;
}

int32 AMA_ActiveSkillUpgradeNPC::GetSlotIndexForChoice(FName ChoiceId, int32 ChoiceIndex) const
{
	if (ChoiceId == UpgradeSlot1ChoiceId)
	{
		return 0;
	}
	if (ChoiceId == UpgradeSlot2ChoiceId)
	{
		return 1;
	}

	return ChoiceIndex >= 0 && ChoiceIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount
		? ChoiceIndex
		: INDEX_NONE;
}

FText AMA_ActiveSkillUpgradeNPC::GetSkillDisplayName(const UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex) const
{
	if (!ActiveSkillComponent)
	{
		return FText::GetEmpty();
	}

	const TSubclassOf<UMA_ActiveSkill> SkillClass = ActiveSkillComponent->GetSkillClassInSlot(SlotIndex);
	const UMA_ActiveSkill* SkillCDO = SkillClass ? SkillClass->GetDefaultObject<UMA_ActiveSkill>() : nullptr;
	if (SkillCDO && !SkillCDO->GetDisplayName().IsEmpty())
	{
		return SkillCDO->GetDisplayName();
	}

	return FText::FromString(GetNameSafe(SkillClass.Get()));
}

UMA_ActiveSkillComponent* AMA_ActiveSkillUpgradeNPC::GetActiveSkillComponent() const
{
	AMA_CharacterBase* Player = GetInteractingPlayer();
	return Player ? Player->GetMAActiveSkillComponent() : nullptr;
}

bool AMA_ActiveSkillUpgradeNPC::HasAnyActiveSkill() const
{
	const UMA_ActiveSkillComponent* ActiveSkillComponent = GetActiveSkillComponent();
	if (!ActiveSkillComponent)
	{
		return false;
	}

	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		if (!ActiveSkillComponent->IsSlotEmpty(SlotIndex))
		{
			return true;
		}
	}

	return false;
}
