#pragma once

#include "CoreMinimal.h"
#include "Room/MA_RoomRewardActor.h"
#include "MA_ActiveSkillRoomRewardActor.generated.h"

/** RewardPool에 등록하거나 바닥에 드롭할 ActiveSkill 보상 액터. RewardType 기본값이 Active다. */
UCLASS()
class MOCHIADVANTURE_API AMA_ActiveSkillRoomRewardActor : public AMA_RoomRewardActor
{
	GENERATED_BODY()

public:
	AMA_ActiveSkillRoomRewardActor();

	static AMA_ActiveSkillRoomRewardActor* SpawnActiveSkillRewardNearCharacter(
		AMA_CharacterBase* Character,
		TSubclassOf<UMA_ActiveSkill> InSkillClass,
		const FMA_RewardItemInfo& InRewardInfo = FMA_RewardItemInfo(),
		int32 InSkillLevel = 1);

	static FMA_RewardItemInfo MakeRewardInfoForSkill(
		TSubclassOf<UMA_ActiveSkill> InSkillClass,
		const FMA_RewardItemInfo& InRewardInfo = FMA_RewardItemInfo());

	UFUNCTION(BlueprintCallable, Category = "Reward|ActiveSkill")
	void InitializeActiveSkillReward(TSubclassOf<UMA_ActiveSkill> InSkillClass, const FMA_RewardItemInfo& InRewardInfo, int32 InSoulConversionAmount, int32 InSkillLevel = 1);

	UFUNCTION(BlueprintCallable, Category = "Reward|ActiveSkill")
	bool ConvertActiveSkillRewardToSoul(AMA_CharacterBase* Player);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void OnInteractHeld(AMA_CharacterBase* Player, float HeldDuration) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill", meta = (ClampMin = "0", ToolTip = "이 ActiveSkill 토큰을 분해할 때 지급할 Soul 수량입니다. 레벨이 높으면 스폰 시 투자 환급량이 더해집니다."))
	int32 SoulConversionAmount = 10;

private:
	UFUNCTION()
	void HandleSoulConvertRequested();

	void RefreshActiveSkillRewardInfo();
};
