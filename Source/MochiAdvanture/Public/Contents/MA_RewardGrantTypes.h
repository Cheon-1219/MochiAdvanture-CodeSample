#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "MA_RewardGrantTypes.generated.h"

class UTexture2D;

/**
 * 보상 수령 시 캐릭터에게 부여할 태그 + 효과 묶음.
 *
 * 태그는 PlayerState의 PersistentTags에 적용되고, EffectModifier는 CombatComponent에 스택된다.
 * 토큰 수량이 2 이상일 때 태그는 결과적으로 한 번만 보유하지만 EffectModifier는 수량만큼 스택될 수 있다.
 */
USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FRewardGrantData
{
	GENERATED_BODY()

	/** 제거할 태그 목록. GrantedTags보다 먼저 적용된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Effect", meta = (Categories = "State.Skill,State.Effect,State.CC,State.Immune,Attack,Set.Tier"))
	FGameplayTagContainer RemovedTags;

	/** 부여할 태그 목록. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Effect", meta = (Categories = "State.Skill,State.Effect,State.CC,State.Immune,Attack,Set.Tier"))
	FGameplayTagContainer GrantedTags;

	/**
	 * 투사체 효과 수치. UMA_ProjectileEffect 서브클래스를 인라인으로 편집한다.
	 * nullptr이면 투사체 효과 없음.
	 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Reward|Effect")
	TObjectPtr<UMA_ProjectileEffect> ProjectileEffectModifier;

	/**
	 * 패시브 효과 수치. UMA_PassiveEffect 서브클래스를 인라인으로 편집한다.
	 * nullptr이면 패시브 효과 없음.
	 */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Reward|Effect")
	TObjectPtr<UMA_PassiveEffect> PassiveEffectModifier;
};

/**
 * Token 표시 정보와 실제 보상 지급 payload.
 *
 * Reward Token DataAsset의 Value로 사용한다.
 */
USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RewardTokenPayload
{
	GENERATED_BODY()

	/** UI에 표시할 Token 이름. 예: State.Effect.Split -> "분열". 비워두면 태그 문자열을 fallback으로 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Display")
	FText DisplayName;

	/** Token 효과에 대한 설명. RunOverview 등 상세 UI에서 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Display", meta = (MultiLine = "true"))
	FText Description;

	/** UI에 표시할 Token 아이콘. Set Token 슬롯처럼 작은 배지형 표시에서 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Display")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 한 Reward에 여러 Token이 있을 때 Description 표시 순서. 낮을수록 먼저 표시된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Display")
	int32 DisplayPriority = 0;

	/** RunOverview의 Token 목록에 표시할지 여부. 스탯/회복/소울 전용 Token은 필요하면 꺼둔다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Display")
	bool bShowInRunOverview = true;

	/** 수령 시 PlayerState에 추가할 스탯 증가분. 0인 항목은 무시된다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat")
	FMAStatModifier StatModifier;

	/**
	 * 수령 시 PlayerState에 저장되는 배율 스탯 증가분.
	 * 이후 획득하는 StatModifier까지 포함한 PreClampStats 전체에 매 재계산마다 다시 적용된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat")
	FMAStatScaleModifier StatScaleModifier;

	/**
	 * 수령 시 PlayerState에 저장되는 최종 배율 스탯 증가분.
	 * StatScaleModifier 적용 이후 각 보상 값이 서로 곱연산으로 적용된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat")
	FMAStatScaleModifier FinalStatScaleModifier;

	/**
	 * 수령 시 회복할 체력량. MaxHealth 증가 없이 CurrentHealth만 채운다.
	 * 0이면 체력 회복 없음. StatModifier.MaxHealthAdd와 동시에 설정하면 둘 다 적용된다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat", meta = (ClampMin = "0.0"))
	float HealAmount = 0.f;

	/** 수령 시 MaxHealth에 비례해 회복한다. 1.0이면 최대체력만큼 회복. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat", meta = (ClampMin = "0.0"))
	float MaxHealthHealRatio = 0.f;

	/** 수령 시 지급할 Soul 수량. 0이면 지급 없음. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Stat", meta = (ClampMin = "0"))
	int32 SoulAmount = 0;

	/**
	 * 수령 시 제거/부여할 태그 + 효과 목록.
	 * 태그를 빼는 토큰: RemovedTags만 채운다.
	 * 태그만 주는 토큰: GrantedTags만 채운다.
	 * 효과 수치가 있는 토큰: EffectModifier도 채운다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Effect")
	TArray<FRewardGrantData> Grants;
};
