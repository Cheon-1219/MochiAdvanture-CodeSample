#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "MA_CheatManager.generated.h"

/**
 * 콘솔 커맨드로 PlayerState의 스탯과 영속 태그를 조작하는 치트 매니저.
 *
 * 사용 예시 (콘솔 ~ 키):
 *   MA.AddStat Damage 50
 *   MA.AddStat AttackSpeed 5
 *   MA.ClearStats
 *   MA.AddTag Attack.Color.Red
 *   MA.RemoveTag Attack.Color.Red
 *   MA.ListStats
 *   MA.ListTags
 */
UCLASS()
class MOCHIADVANTURE_API UMA_CheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/**
	 * 지정한 스탯에 값을 추가한다. RecalculateFinalStats까지 즉시 호출.
	 * StatName: MaxHealth / Damage / AttackSpeed / ProjectileSpeed / Range /
	 *           ProjectileCount / SpreadAngle / MaxSpeed / ProjectileScale / Pierce
	 */
	UFUNCTION(Exec)
	void MA_AddStat(const FString& StatName, float Value);

	/** 모든 StatModifier를 제거하고 FinalStats를 BaseStats로 재계산한다. */
	UFUNCTION(Exec)
	void MA_ClearStats();

	/** 영속 태그를 추가한다. (예: Attack.Color.Red) */
	UFUNCTION(Exec)
	void MA_AddTag(const FString& TagName);

	/** 영속 태그를 제거한다. */
	UFUNCTION(Exec)
	void MA_RemoveTag(const FString& TagName);

	/** 현재 FinalStats를 로그로 출력한다. */
	UFUNCTION(Exec)
	void MA_ListStats();

	/** 현재 PersistentTags를 로그로 출력한다. */
	UFUNCTION(Exec)
	void MA_ListTags();

	/** 현재 수령한 Reward 클래스명 목록을 로그로 출력한다. */
	UFUNCTION(Exec)
	void MA_ListRewards();

	/** 모든 스탯에 999를 추가한다. */
	UFUNCTION(Exec)
	void MA_GodMode();

private:
	class AMA_PlayerStateBase* GetPlayerState() const;
};
