#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Contents/MA_RewardGrantTypes.h"
#include "MA_RewardTokenPayloadDataAsset.generated.h"

/**
 * Reward Token 태그별 실제 지급 payload 매핑 데이터.
 *
 * Key는 State.Stat.*, State.Skill.*, State.Effect.*, State.CC.*, State.Immune.*, State.Reward.*, Attack.*, Set.Token.* 및 Set.Tier.* 계열 GameplayTag를 사용한다.
 * State.Effect.Minion 부모 태그는 분류용이고, 실제 payload는 자식 태그에 지정한다.
 */
UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RewardTokenPayloadDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Token 태그 -> UI 표시 정보와 실제 지급 payload. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward|Token", meta = (Categories = "State.Stat,State.Skill,State.Effect,State.CC,State.Immune,State.Reward,Attack,Set.Token,Set.Tier", TitleProperty = "DisplayName"))
	TMap<FGameplayTag, FMA_RewardTokenPayload> TokenPayloads;

#if WITH_EDITORONLY_DATA
	/** 마지막 ValidateRewardTokenGraph 실행 결과. */
	UPROPERTY(VisibleAnywhere, Category = "Validation")
	TArray<FString> ValidationMessages;
#endif

#if WITH_EDITOR
	/** TokenPayloads를 GameplayTag 이름 오름차순으로 정렬한다. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByTokenTag();

	/** TokenPayloads를 DisplayPriority, DisplayName, GameplayTag 순으로 정렬한다. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByDisplayOrder();

	/** Reward/Set/Effect Token 연결 누락과 과한 중복 설정을 검사한다. */
	UFUNCTION(CallInEditor, Category = "Validation")
	void ValidateRewardTokenGraph();
#endif
};
