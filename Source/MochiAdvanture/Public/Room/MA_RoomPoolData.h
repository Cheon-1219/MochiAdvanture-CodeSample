#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_RoomPoolData.generated.h"

class AMA_RoomRewardActor;
class AMA_AICharacterBase;
class AMA_BaseNPC;
class USoundBase;

// ─────────────────────────────────────────────────────────────
//  Enums
// ─────────────────────────────────────────────────────────────

/** 방의 역할 타입. RunSubsystem의 룸 선택 알고리즘에서 사용. */
UENUM(BlueprintType)
enum class ERoomType : uint8
{
	Start,
	Combat,
	Elite,
	Rest,
	Shop,
	Event,
	Boss,
	Haven, // 쉼터/마을 등 비전투 거점 타입. 등장 깊이는 RoomExitOfferGenerationData의 Progression 설정에서 제어.
	Gem,   // 전투 후 메타 성장 재화를 지급하는 방 타입.
	Error  // 유효 후보가 없을 때 할당 — 이 포탈은 이동 불가
};

// Deprecated: Room environment selection is disabled. Interior/Exterior logic was removed from room generation.
// UENUM(BlueprintType)
// enum class EMapEnvironment : uint8
// {
// 	Any,
// 	Interior,
// 	Exterior
// };

/** 런 진행 페이즈. 깊이에 따라 결정됨. (First≤9 / Second≤19 / Third≤29 / Fourth 30+) */
UENUM(BlueprintType)
enum class ERunPhase : uint8
{
	First,
	Second,
	Third,
	Fourth,
	Hidden
};

// ─────────────────────────────────────────────────────────────
//  Reward System
// ─────────────────────────────────────────────────────────────

/** 희귀도별 보상 등장 가중치. 0이면 해당 희귀도 미등장. */
USTRUCT(BlueprintType)
struct FRarityWeightEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EMA_RewardRarity Rarity = EMA_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float Weight = 1.0f;
};

// ─────────────────────────────────────────────────────────────
//  Wave System
// ─────────────────────────────────────────────────────────────

/** 웨이브 내 개별 적 스폰 항목. */
USTRUCT(BlueprintType)
struct FEnemySpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TSubclassOf<AMA_AICharacterBase> EnemyClass;

	/** 에디터 배열 접힘 상태에서 적 이름을 표시하기 위한 제목. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	FString DisplayTitle;
};

/** 단일 웨이브 정의. Enemies 목록과 시작 방식을 지정. */
USTRUCT(BlueprintType)
struct FWaveDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (TitleProperty = "DisplayTitle"))
	TArray<FEnemySpawnEntry> Enemies;

	/** true이면 이 웨이브의 유효한 적 스폰 항목 순서를 랜덤으로 섞어 스폰한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bRandomizeEnemySpawnOrder = true;

	/**
	 * true이면 WaveTriggerVolume에 플레이어가 진입해야 웨이브 시작.
	 * false이면 이전 웨이브 종료 후 BetweenWaveDelay만큼 대기 후 자동 시작.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bRequiresTrigger = false;
};

// ─────────────────────────────────────────────────────────────
//  NPC System
// ─────────────────────────────────────────────────────────────

/** 룸 로드 시 배치할 NPC 스폰 항목. */
USTRUCT(BlueprintType)
struct FNPCSpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	TSubclassOf<AMA_BaseNPC> NPCClass;

	/**
	 * RoomAnchor의 NPCSpawnPoints 중 사용할 SpawnTag.
	 * None이면 RoomAnchor 중심 위치에 스폰.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	FName SpawnPointTag = NAME_None;

	/** 에디터 배열 접힘 상태에서 NPC 이름과 스폰 태그만 표시하기 위한 제목. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	FString DisplayTitle;
};

// ─────────────────────────────────────────────────────────────
//  Room Definition
// ─────────────────────────────────────────────────────────────

/** 룸 풀에 등록되는 단일 방 정의. */
USTRUCT(BlueprintType)
struct FRoomDefinition
{
	GENERATED_BODY()

	/** 룸을 식별하는 고유 이름. RunSubsystem의 방문 기록에 사용. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RoomID = NAME_None;

	/** 에디터 표시용 제목. PostEditChangeChainProperty에서 자동 생성. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FString DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftObjectPtr<UWorld> LevelAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ERoomType RoomType = ERoomType::Event;

	// Deprecated: Room environment selection is disabled. Room candidates no longer filter by Interior/Exterior.
	// UPROPERTY(EditAnywhere, BlueprintReadOnly)
	// EMapEnvironment MapEnvironment = EMapEnvironment::Any;

	/** 이 방이 등장 가능한 페이즈 목록. 비어있으면 모든 페이즈에서 허용. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<ERunPhase> AllowedPhase;

	/** 이 방이 선택될 수 있는 최소 깊이. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MinDepth = 0;

	/** 이 방이 선택될 수 있는 최대 깊이. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxDepth = 999;

	/** 가중치 랜덤 선택에 사용되는 가중치. 높을수록 자주 선택됨. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Weight = 1.0f;

	/** true면 한 번 방문한 후 후보에서 제외. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bUnique = false;

	/**
	 * 이 방에서 재생될 BGM.
	 * null이면 BGM 종료. 이전 방과 동일하면 끊김 없이 유지.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> BGM = nullptr;

	/**
	 * 전투 웨이브 목록. 비어있으면 입장 즉시 클리어 처리 (비전투 방).
	 * 웨이브 순서대로 적이 스폰되며, bRequiresTrigger로 시작 방식 개별 지정 가능.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TArray<FWaveDefinition> Waves;

	/**
	 * 룸 로드 직후 RoomAnchor의 NPCSpawnPoints에 스폰할 NPC 목록.
	 * 비어있으면 NPC를 스폰하지 않는다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC", meta = (TitleProperty = "DisplayTitle"))
	TArray<FNPCSpawnEntry> NPCSpawns;

	/** LevelAsset 패키지 경로에서 짧은 레벨 이름만 추출해 반환. 스트리밍 로드에 사용. */
	FName GetLevelName() const
	{
		if (LevelAsset.IsNull())
		{
			return NAME_None;
		}

		const FString PackagePath = LevelAsset.ToSoftObjectPath().GetLongPackageName();
		return FName(*FPackageName::GetShortName(PackagePath));
	}
};

// ─────────────────────────────────────────────────────────────
//  Data Asset
// ─────────────────────────────────────────────────────────────

UCLASS()
class MOCHIADVANTURE_API UMA_RoomPoolData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 모든 방 정의 목록. 에디터에서 인덱스 옆에 DisplayTitle이 표시됨. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (TitleProperty = "DisplayTitle"))
	TArray<FRoomDefinition> Rooms;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
	virtual void PostLoad() override;

	/** MinDepth 기준으로 Rooms 배열을 오름차순 정렬. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByDepth();

	/** RoomID 기준으로 Rooms 배열을 오름차순 정렬. */
	UFUNCTION(CallInEditor, Category = "Editor")
	void SortByRoomID();
#endif
};
