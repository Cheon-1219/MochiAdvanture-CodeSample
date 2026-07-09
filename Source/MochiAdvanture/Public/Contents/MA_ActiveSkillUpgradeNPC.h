#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_BaseNPC.h"
#include "MA_ActiveSkillUpgradeNPC.generated.h"

class UMA_ActiveSkillComponent;

/**
 * Soul을 사용해 현재 장착 중인 ActiveSkill 슬롯을 강화하는 전용 NPC.
 * BaseNPC의 2개 선택지를 ActiveSkill 1/2번 슬롯 강화로 동적 구성한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_ActiveSkillUpgradeNPC : public AMA_BaseNPC
{
	GENERATED_BODY()

public:
	AMA_ActiveSkillUpgradeNPC();

	virtual FText GetNPCBodyText_Implementation() const override;
	virtual TArray<FMA_NPCChoice> GetNPCChoices_Implementation() override;
	virtual void HandleNPCChoiceSelected_Implementation(FName ChoiceId, int32 ChoiceIndex) override;

protected:
	virtual bool CanUseNPCChoice(FName ChoiceId, int32 ChoiceIndex) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "NPC 본문 텍스트입니다. {0} 위치에 현재 보유 Soul 수량이 들어갑니다."))
	FText BodyTextFormat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "강화 선택지 텍스트입니다. {0}=슬롯 번호, {1}=스킬 이름, {2}=현재 레벨, {3}=다음 레벨입니다."))
	FText UpgradeChoiceTextFormat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "강화 선택지 설명입니다. {0}=필요 Soul, {1}=현재 보유 Soul입니다."))
	FText UpgradeChoiceDescriptionFormat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "빈 슬롯 선택지 텍스트입니다. {0} 위치에 슬롯 번호가 들어갑니다."))
	FText EmptySlotChoiceTextFormat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "빈 슬롯 선택지 설명입니다."))
	FText EmptySlotDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|ActiveSkillUpgrade",
		meta = (ToolTip = "강화할 ActiveSkill이 하나도 없을 때 표시할 본문 텍스트입니다."))
	FText NoActiveSkillsBodyText;

private:
	FMA_NPCChoice BuildUpgradeChoice(int32 SlotIndex) const;
	bool CanUpgradeSlot(int32 SlotIndex, int32* OutCost = nullptr) const;
	int32 GetSoulCount() const;
	int32 GetSlotIndexForChoice(FName ChoiceId, int32 ChoiceIndex) const;
	FText GetSkillDisplayName(const UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex) const;
	UMA_ActiveSkillComponent* GetActiveSkillComponent() const;
	bool HasAnyActiveSkill() const;
};
