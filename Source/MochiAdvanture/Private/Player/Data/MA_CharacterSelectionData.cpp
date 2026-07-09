#include "Player/Data/MA_CharacterSelectionData.h"

#include "Player/Components/MA_ActiveSkillComponent.h"

void UMA_CharacterSelectionData::ApplyActiveSkillLoadoutToPlayer(AMA_CharacterBase* Player) const
{
	if (!IsValid(Player))
	{
		return;
	}

	UMA_ActiveSkillComponent* ActiveSkillComponent = Player->GetMAActiveSkillComponent();
	if (!ActiveSkillComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CharacterSelectionData] ActiveSkillComponent is missing on %s."), *GetNameSafe(Player));
		return;
	}

	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		TSubclassOf<UMA_ActiveSkill> PreviousSkillClass;
		ActiveSkillComponent->EquipSkill(SlotIndex, nullptr, PreviousSkillClass);
	}

	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		const TSubclassOf<UMA_ActiveSkill> SkillClass = InitialActiveSkills.GetSkillClass(SlotIndex);
		if (!SkillClass)
		{
			continue;
		}

		TSubclassOf<UMA_ActiveSkill> PreviousSkillClass;
		if (!ActiveSkillComponent->EquipSkill(SlotIndex, SkillClass, PreviousSkillClass))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CharacterSelectionData] Failed to equip initial ActiveSkill. CharacterData=%s Slot=%d Skill=%s"),
				*GetNameSafe(this),
				SlotIndex + 1,
				*GetNameSafe(SkillClass.Get()));
		}
	}
}
