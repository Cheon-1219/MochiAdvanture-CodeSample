#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MA_RunSystemSettings.generated.h"

class UMA_ScreenFadeWidget;
class UMA_RoomPoolData;
class UMA_RunMapGenerationData;
class UMA_RoomExitOfferGenerationData;
class UMA_RunCurseDataAsset;
class UMA_ExperienceLevelDataAsset;
class UMA_LevelUpStatDataAsset;
class UMA_RarityColorData;
class UMA_ElementVisualData;
class UMA_ActiveSkillReplaceWidget;
class UMA_RewardChoiceWidget;
class UMA_RewardItemPoolData;
class UMA_RewardRarityWeightData;
class UMA_RewardTokenPayloadDataAsset;
class UMA_SetEffectDataAsset;
class UMA_CharacterSelectionData;
class AMA_ActiveSkillRoomRewardActor;
class USoundMix;
class USoundClass;

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Mochi Run System"))
class MOCHIADVANTURE_API UMA_RunSystemSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// ── 룸 풀 ───────────────────────────────────
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ToolTip = "런에서 사용할 전체 룸 풀 데이터입니다. 방 타입, 스트리밍 레벨, 보상 설정을 여기서 가져옵니다."))
	TSoftObjectPtr<UMA_RoomPoolData> RoomPoolData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ToolTip = "Slay the Spire식 노드 맵 생성에 사용할 데이터입니다. 지도 UI fallback이나 기존 맵 흐름에서 참조합니다."))
	TSoftObjectPtr<UMA_RunMapGenerationData> RunMapGenerationData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (ToolTip = "Hades식 런 진행 및 출구 후보 생성 규칙 데이터입니다. 시작 방, 지역 길이, 보스 Depth, Combat/Elite 토큰 표시, Shop/Event/Gem 제안 횟수, Gem 보상량을 설정합니다."))
	TSoftObjectPtr<UMA_RoomExitOfferGenerationData> RoomExitOfferGenerationData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Curse", meta = (ToolTip = "전투/엘리트 선택으로 누적되는 저주와 강화 규칙 데이터입니다."))
	TSoftObjectPtr<UMA_RunCurseDataAsset> RunCurseData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Experience", meta = (ToolTip = "플레이어 레벨별 필요 경험치 데이터입니다. 배열 0번은 1->2 필요 경험치입니다."))
	TSoftObjectPtr<UMA_ExperienceLevelDataAsset> ExperienceLevelData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Experience", meta = (ToolTip = "레벨업 Stat Point 지급량과 투자 가능한 묶음 스탯 목록입니다. 비워두면 레벨업 스탯 투자는 비활성화됩니다."))
	TSoftObjectPtr<UMA_LevelUpStatDataAsset> LevelUpStatData;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Experience|Message", meta = (ToolTip = "플레이어 레벨업 시 ShowPlayerMessage 큐에 넣을 메시지입니다. {0}은 새 레벨로 치환됩니다. 비워두면 메시지를 표시하지 않습니다."))
	FText PlayerLevelUpMessageFormat = NSLOCTEXT("MA_RunSystemSettings", "PlayerLevelUpMessageFormat", "Level Up! Lv. {0}");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Experience|Message", meta = (ToolTip = "플레이어 레벨업 메시지 색상입니다."))
	FLinearColor PlayerLevelUpMessageColor = FLinearColor(0.45f, 0.9f, 1.f, 1.f);

	// 새 런 시작 시 현재 플레이어로 간주할 기본 캐릭터. Start 방 선택 액터와 자리 교체할 때 사용된다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Run|Character", meta = (ToolTip = "새 런 시작 시 기본 플레이어 캐릭터로 사용할 캐릭터 선택 데이터입니다. Start 방 선택 액터와 자리 교체할 때 사용합니다."))
	TSoftObjectPtr<UMA_CharacterSelectionData> DefaultCharacterSelectionData;

	// ── UI ──────────────────────────────────────
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "UI", meta = (ToolTip = "방 이동이나 화면 전환에 사용할 페이드 위젯 클래스입니다."))
	TSoftClassPtr<UMA_ScreenFadeWidget> FadeWidgetClass;

	// ── 보상 ────────────────────────────────────
	// GameMode가 룸 클리어 시 스폰할 보상 액터 클래스
	// UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward")
	// TSoftClassPtr<AMA_RoomRewardActor> RewardActorClass;

	// 희귀도별 Border/텍스트 색상 테이블
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ToolTip = "희귀도별 UI 색상을 정의한 데이터입니다. 보상 선택 UI와 표시 위젯에서 사용합니다."))
	TSoftObjectPtr<UMA_RarityColorData> RarityColorData;

	// 속성별 공통 표시 색상 테이블. Set Token, Damage Number, Set Effect 피드백에서 공유한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|Element", meta = (ToolTip = "속성별 공통 표시 색상 데이터입니다. Set Token, Damage Number, Set Effect 피드백에서 공유합니다."))
	TSoftObjectPtr<UMA_ElementVisualData> ElementVisualData;

	// 전체 보상 아이템 풀 (희귀도 → 아이템 클래스 배열)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ToolTip = "전체 보상 아이템 풀 데이터입니다. 희귀도별 보상 액터 클래스 목록을 제공합니다."))
	TSoftObjectPtr<UMA_RewardItemPoolData> RewardItemPool;

	// Depth별 보상 선택 UI의 희귀도 등장 가중치
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ToolTip = "Depth별 보상 선택 UI의 희귀도 등장 가중치 데이터입니다."))
	TSoftObjectPtr<UMA_RewardRarityWeightData> RewardRarityWeightData;

	// RoomClear 이후 즉시 띄울 보상 선택 UI
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (ToolTip = "RoomClear 이후 즉시 표시할 보상 선택 위젯 클래스입니다."))
	TSoftClassPtr<UMA_RewardChoiceWidget> RewardChoiceWidgetClass;

	// ActiveSkill 보상 수령 시 두 슬롯이 모두 찬 경우 띄울 교체 UI
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill", meta = (ToolTip = "ActiveSkill 보상 수령 시 두 슬롯이 모두 찬 경우 표시할 교체 위젯 클래스입니다."))
	TSoftClassPtr<UMA_ActiveSkillReplaceWidget> ActiveSkillReplaceWidgetClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill", meta = (ToolTip = "교체/거절 시 바닥에 떨어질 ActiveSkill 보상 액터 클래스입니다. 비워두면 C++ 기본 액터를 사용합니다."))
	TSoftClassPtr<AMA_ActiveSkillRoomRewardActor> ActiveSkillRoomRewardActorClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill", meta = (ClampMin = "0", ToolTip = "바닥에 놓인 ActiveSkill 보상을 Soul로 변환할 때 지급할 기본 수량입니다. 스킬 레벨 환급량은 여기에 추가됩니다."))
	int32 ActiveSkillRoomRewardSoulAmount = 10;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill|Upgrade", meta = (ClampMin = "0", ToolTip = "ActiveSkill을 현재 레벨에서 다음 레벨로 올릴 때 필요한 기본 Soul 비용입니다."))
	int32 ActiveSkillUpgradeBaseCost = 10;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill|Upgrade", meta = (ClampMin = "0", ToolTip = "ActiveSkill 레벨이 높아질수록 추가되는 레벨당 Soul 비용입니다. 현재 레벨 1이면 추가 비용은 0입니다."))
	int32 ActiveSkillUpgradeCostPerLevel = 10;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|ActiveSkill|Upgrade", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "레벨이 오른 ActiveSkill을 분해할 때 누적 Soul 투자 비용 중 돌려받는 비율입니다. 0.5면 투자한 비용의 절반을 돌려받습니다."))
	float ActiveSkillRefundRatio = 0.5f;

	// Reward Token 표시/효과 payload 공통 테이블. 개별 RewardActor가 비워져 있으면 이 값을 fallback으로 사용한다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|Token", meta = (ToolTip = "Reward Token 표시와 효과 Payload 공통 데이터입니다. 개별 RewardActor 설정이 비어 있으면 이 값을 fallback으로 사용합니다."))
	TSoftObjectPtr<UMA_RewardTokenPayloadDataAsset> RewardTokenPayloadData;

	// Reward Token 누적 개수에 따라 열리는 세트 효과 규칙.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward|Set", meta = (ToolTip = "Reward Token 누적 개수에 따라 열리는 세트 효과 규칙 데이터입니다."))
	TSoftObjectPtr<UMA_SetEffectDataAsset> SetEffectData;

	// ── VFX ───────────────────────────────────
	// 공통 Effect VFX가 동시에 유지할 최대 활성 Niagara 컴포넌트 수. 0이면 공통 Effect VFX를 스폰하지 않는다.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "VFX", meta = (ClampMin = "0", UIMin = "0", ToolTip = "공통 Effect VFX가 동시에 유지할 최대 활성 Niagara 컴포넌트 수입니다. 0이면 공통 Effect VFX를 스폰하지 않습니다."))
	int32 MaxActiveEffectVFX = 40;

	// ── 사운드 ──────────────────────────────────
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ToolTip = "게임 전체 사운드 믹스 설정입니다."))
	TSoftObjectPtr<USoundMix> SoundMix;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ToolTip = "마스터 볼륨을 제어할 사운드 클래스입니다."))
	TSoftObjectPtr<USoundClass> MasterSoundClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ToolTip = "BGM 볼륨을 제어할 사운드 클래스입니다."))
	TSoftObjectPtr<USoundClass> BGMSoundClass;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ToolTip = "효과음 볼륨을 제어할 사운드 클래스입니다."))
	TSoftObjectPtr<USoundClass> SFXSoundClass;
};
