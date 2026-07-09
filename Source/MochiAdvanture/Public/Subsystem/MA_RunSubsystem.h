#pragma once

#include "CoreMinimal.h"
#include "Room/MA_RoomPoolData.h"
#include "Contents/MA_RewardItemInfo.h"
#include "GameplayTagContainer.h"
#include "Player/Data/MA_CharacterSelectionData.h"
#include "Run/MA_ExperienceLevelDataAsset.h"
#include "Run/MA_LevelUpStatDataAsset.h"
#include "Run/MA_RunCurseDataAsset.h"
#include "Run/MA_RunMapTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MA_RunSubsystem.generated.h"

class UMA_RunMapGenerationData;
class UMA_RoomExitOfferGenerationData;
class UMA_RunCurseDataAsset;
class UMA_ExperienceLevelDataAsset;
class UMA_LevelUpStatDataAsset;
class UMA_RunMapGenerator;
class UMA_SetEffectDataAsset;
class AMA_CharacterBase;
struct FMA_SetEffectTier;

/**
 * 런 전체에 걸친 영속 상태(시드, 깊이, 방문 기록 등)를 관리하는 GameInstance 서브시스템.
 * 룸 선택 알고리즘(가중치 랜덤)과 페이즈 계산을 담당.
 * 룸 라이프사이클 이벤트(클리어, 보상)는 AMA_RunGameMode가 처리하고
 * 상태 반영만 이 서브시스템에 위임한다.
 */

/** 런 진행 중 유지되는 영속 상태. */
USTRUCT(BlueprintType)
struct FRunState
{
	GENERATED_BODY();

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런의 난수 시드입니다. 같은 시드에서는 가능한 한 같은 진행을 재현하는 데 사용합니다."))
	int32 Seed = 0;

	/** 현재까지 진행한 깊이. 룸 클리어 시 1 증가. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재까지 진행한 절대 Depth입니다. 실제 방 입장 확정 시 갱신됩니다."))
	int32 CurrentDepth = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 클리어한 방 수입니다. 방 클리어 처리 시 증가합니다."))
	int32 RoomsCleared = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 Depth를 기준으로 계산된 런 페이즈입니다."))
	ERunPhase CurrentPhase = ERunPhase::First;

	/** 현재 방의 RoomID. FindCurrentRoomDefinition에서 룸 정의 탐색에 사용. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 입장해 있는 방의 RoomID입니다. 룸 정의 탐색과 방문 기록에 사용합니다."))
	FName CurrentRoomID = NAME_None;

	/** 현재 로드된 스트리밍 레벨 이름. 직전 룸 중복 선택 방지에 사용. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 로드된 스트리밍 레벨 이름입니다. 직전 방과 같은 레벨이 다시 제안되는 것을 막는 데 사용합니다."))
	FName CurrentStreamingLevelName = NAME_None;

	// Deprecated: Room environment selection is disabled. Current room environment is no longer tracked.
	// UPROPERTY(BlueprintReadOnly)
	// EMapEnvironment CurrentRoomEnvironment = EMapEnvironment::Any;

	/** 방문한 RoomID 목록. bUnique 방 재방문 방지에 사용. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 방문한 RoomID 목록입니다. Unique 방의 재방문 방지에 사용합니다."))
	TArray<FName> VisitedRoomIDs;

	/** 이번 런에서 수령한 보상 액터 클래스 목록. 중복 획득도 획득 횟수만큼 기록한다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 수령한 보상 액터 클래스 목록입니다. 중복 획득도 횟수만큼 기록합니다."))
	TArray<TSoftClassPtr<AMA_RoomRewardActor>> CollectedRewardClasses;

	/** 이번 런에서 수령한 보상의 UI 표시 정보 목록. RunOverview의 Items 탭 표시 데이터다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 수령한 보상의 UI 표시 정보 목록입니다. RunOverview의 Items 탭에서 사용합니다."))
	TArray<FMA_RewardItemInfo> CollectedRewardInfos;

	/** 이번 런에서 Available Reward 후보에서 제외할 보상 액터 클래스 목록. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 Available Reward 후보에서 제외할 보상 액터 클래스 목록입니다."))
	TArray<TSoftClassPtr<AMA_RoomRewardActor>> UnavailableRewardClasses;

	/** 이번 런에서 획득한 Reward Token 누적 수량. 세트 효과 판정과 RunOverview 표시의 기준 데이터다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 획득한 Reward Token 누적 수량입니다. 세트 효과 판정과 RunOverview 표시에 사용합니다."))
	TMap<FGameplayTag, int32> CollectedRewardTokenCounts;

	/** 이번 런에서 선택된 태생 타입. None이면 아직 태생이 없다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 선택된 태생 타입입니다. None이면 아직 태생이 선택되지 않은 상태입니다."))
	EMA_OriginType OriginType = EMA_OriginType::None;

	/** 태생 세부 구분용 GameplayTag. 실제 효과/분기 조건에 사용한다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "태생 세부 구분용 GameplayTag입니다. 실제 효과와 분기 조건에 사용합니다."))
	FGameplayTag OriginTag;

	/** HUD 표시용 캐릭터/태생 정보. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "HUD에 표시할 캐릭터/태생 보상 정보입니다."))
	FMA_RewardItemInfo OriginRewardInfo;

	/** 이번 런에서 획득한 누적 Soul 수. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 획득한 누적 Soul 수입니다."))
	int32 TotalSouls = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런의 현재 플레이어 레벨입니다."))
	int32 PlayerLevel = 1;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 레벨에서 누적된 경험치입니다."))
	int32 CurrentExperience = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 획득한 총 경험치입니다. 최대 레벨 이후에는 증가하지 않습니다."))
	int32 TotalExperience = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "레벨업으로 얻었고 아직 사용하지 않은 Stat Point입니다."))
	int32 UnspentStatPoints = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "레벨업 Stat Point로 강화한 묶음 스탯별 랭크입니다."))
	TMap<FGameplayTag, int32> LevelUpStatRanks;

	/** 전투/엘리트 방 선택으로 누적되는 현재 저주 스택. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "전투/엘리트 방 선택으로 누적되는 현재 저주 스택입니다."))
	int32 CurseStack = 0;

	/** 이번 런에서 출구 후보로 실제 제안된 RoomType 횟수. 선택하지 않아도 제안되면 증가한다. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 출구 후보로 실제 표시된 RoomType별 횟수입니다. 선택하지 않아도 제안되면 증가합니다."))
	TMap<ERoomType, int32> RunOfferedRoomTypeCounts;

	/** 현재 지역에서 출구 후보로 실제 제안된 RoomType 횟수. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 지역에서 출구 후보로 실제 표시된 RoomType별 횟수입니다. 선택하지 않아도 제안되면 증가합니다."))
	TMap<ERoomType, int32> RegionOfferedRoomTypeCounts;

	/** 이번 런에서 실제 입장한 RoomType 횟수. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이번 런에서 실제 입장한 RoomType별 횟수입니다."))
	TMap<ERoomType, int32> RunEnteredRoomTypeCounts;

	/** 현재 지역에서 실제 입장한 RoomType 횟수. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 지역에서 실제 입장한 RoomType별 횟수입니다."))
	TMap<ERoomType, int32> RegionEnteredRoomTypeCounts;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 진행 중인 지역 인덱스입니다. 이후 다지역 확장 시 지역별 제안 카운트 초기화 기준으로 사용합니다."))
	int32 CurrentRegionIndex = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 지역의 시작 절대 Depth입니다. Boss Depth와 다음 지역 시작 방 계산에 사용합니다."))
	int32 CurrentRegionStartDepth = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "현재 방 클리어 보상에 적용할 출구 선택 테마 토큰입니다. Combat/Elite 포탈에서 선택한 Set.Token 값입니다."))
	FGameplayTag CurrentRewardThemeToken;
};

/** Soul 수량 변경 시 브로드캐스트. PlayerHUD에서 구독해 수량 표시 갱신. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSoulCountChanged, int32, NewSoulCount);

/** 경험치 변경 시 브로드캐스트. PlayerHUD에서 구독해 레벨/경험치 표시 갱신. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnExperienceChanged, int32, NewLevel, int32, CurrentExperience, int32, RequiredExperience, bool, bIsMaxLevel);

/** 레벨업 시 브로드캐스트. 이후 스탯 선택 UI 진입점으로 사용한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerLevelChanged, int32, NewLevel);

/** 레벨업 Stat Point 수량 변경 시 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLevelUpStatPointsChanged, int32, NewUnspentStatPoints);

/** 레벨업 스탯 랭크 변경 시 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLevelUpStatsChanged);

/** 보상 수령 시 브로드캐스트. HUD에서 구독해 아이콘 추가. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardIconAdded, const FMA_RewardItemInfo&, RewardInfo);

/** 태생 설정 시 브로드캐스트. HUD에서 구독해 태생 슬롯을 갱신. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOriginChanged, EMA_OriginType, OriginType, const FMA_RewardItemInfo&, OriginRewardInfo);

/** 방 입장 확정 시 브로드캐스트. RunState가 완전히 갱신된 직후 호출. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomEntered, const FRunState&, NewRunState);

/** 방 클리어 수 변경 시 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomsClearedChanged, int32, NewRoomsCleared);

/** 저주 스택 변경 시 브로드캐스트. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunCurseStackChanged, int32, NewCurseStack);

/** 생성된 다음 룸 정보. 노드 맵에서 확정된 RoomID를 실제 스트리밍 룸으로 해석한 결과. */
USTRUCT(BlueprintType)
struct FGeneratedRoomResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "다음 방으로 선택된 룸 정의입니다. 스트리밍 레벨, 방 타입, 보상 설정을 포함합니다."))
	FRoomDefinition Room;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "노드 맵에서 선택된 노드 ID입니다. 직접 출구 후보 방식에서는 INDEX_NONE입니다."))
	int32 NodeID = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이 방이 위치한 절대 Depth입니다. 직접 출구 후보 이동과 보상 계산에 사용합니다."))
	int32 AbsoluteDepth = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이 방이 속한 지역 인덱스입니다. 지역별 제안/입장 카운트에 사용합니다."))
	int32 RegionIndex = 0;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이 방의 클리어 보상에 적용할 출구 선택 테마 토큰입니다. Combat/Elite 포탈에서 선택한 Set.Token 값입니다."))
	FGameplayTag RewardThemeToken;
};

/** 방 클리어 후 포탈 하나에 할당되는 다음 방 후보. */
USTRUCT(BlueprintType)
struct FMA_RoomExitOffer
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "이 출구 후보가 이동할 다음 방 정보입니다."))
	FGeneratedRoomResult GeneratedRoom;

	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "포탈 UI에 표시하고 카운트에 반영할 다음 방 타입입니다."))
	ERoomType RoomType = ERoomType::Error;

	/** Combat/Elite 출구에서만 사용하는 보상 테마 토큰. */
	UPROPERTY(BlueprintReadOnly, meta = (ToolTip = "Combat/Elite 출구에서 표시할 보상 테마 토큰입니다. Shop/Boss/Event/Gem에서는 보통 비어 있습니다."))
	FGameplayTag RewardThemeToken;

	bool HasRewardThemeToken() const { return RewardThemeToken.IsValid(); }
};

UCLASS()
class MOCHIADVANTURE_API UMA_RunSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ── 런 제어 ───────────────────────────────────────────────────

	/** 새 런 시작. RunState 초기화 및 RandomStream 시드 설정. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	void StartNewRun(int32 InSeed);

	/** 런 진행 데이터 기준으로 첫 방을 직접 생성한다. 노드 맵을 거치지 않는 Hades식 시작 경로다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Progression")
	bool GenerateStartRoom(FGeneratedRoomResult& OutResult);

	// ── 노드 맵 이동 ───────────────────────────────────────────────

	/** 지도 노드 선택의 최종 판정 지점. 성공 시 해당 노드의 확정 RoomID를 스트리밍 결과로 변환한다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Map")
	bool TrySelectMapNode(int32 NodeID, FGeneratedRoomResult& OutResult);

	/** 지역 시작층이 단일 시작 노드로 구성된 경우, 지도 UI 없이 해당 노드를 선택한다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Map")
	bool TryAutoSelectRegionStartMapNode(FGeneratedRoomResult& OutResult);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Map")
	bool CanSelectMapNode(int32 NodeID) const;

	/** 현재 노드를 클리어 처리하고 다음 선택 가능 노드를 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Map")
	void MarkCurrentMapNodeCleared();

	/** 현재 방의 출구 포탈 수에 맞춰 다음 방 후보를 생성한다. 생성된 후보만 OfferedCount에 반영한다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Exit Offer")
	bool GenerateNextRoomExitOffers(int32 OfferCount, TArray<FMA_RoomExitOffer>& OutOffers);

	UFUNCTION(BlueprintCallable, Category = "Run|Map")
	void RefreshReachableMapNodes();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Map")
	FMA_RunMapData GetRunMapData() const { return RunMapData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Map")
	bool GetMapNodeByID(int32 NodeID, FMA_RunMapNode& OutNode) const;

	/** 포탈 Overlap 후 실제 룸에 입장 확정 시 호출. RunState의 현재 룸 정보 갱신. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	void CommitEnteredRoom(const FRoomDefinition& InRoom);

	void CommitEnteredRoom(const FGeneratedRoomResult& GeneratedRoom);

	/** GameMode가 룸 클리어 후 호출. 클리어 수만 증가하며 Depth는 실제 방 입장 시 CommitEnteredRoom에서 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	void NotifyRoomCleared();

	/** 보상 수령 시 호출. 획득 기록 및 Available 제외 목록 갱신 후 OnRewardCollected 브로드캐스트. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	void NotifyRewardCollected(TSoftClassPtr<AMA_RoomRewardActor> RewardClass, const FMA_RewardItemInfo& RewardInfo, AMA_CharacterBase* Character = nullptr);

	/** 인스턴스에서 확정된 Set Token 구성을 사용해 보상 수령을 기록한다. 랜덤 Set Token Reward용 C++ 경로. */
	void NotifyRewardCollectedWithSetTokens(
		TSoftClassPtr<AMA_RoomRewardActor> RewardClass,
		const FMA_RewardItemInfo& RewardInfo,
		const TMap<FGameplayTag, int32>& SetTokens,
		AMA_CharacterBase* Character = nullptr);

	/** Start 방 캐릭터 선택 상태를 설정한다. 보상 획득 기록에는 영향을 주지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Character")
	void SetSelectedCharacter(UMA_CharacterSelectionData* CharacterData);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Character")
	UMA_CharacterSelectionData* GetSelectedCharacter() const { return SelectedCharacterData.Get(); }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Character")
	bool AreSelectedCharacterEffectsApplied() const { return bSelectedCharacterEffectsApplied; }

	/** 현재 선택 캐릭터 DataAsset을 플레이어에게 적용한다. 이미 적용된 상태면 아무 일도 하지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Run|Character")
	void ApplySelectedCharacterToPlayer(AMA_CharacterBase* Player);

	UFUNCTION(BlueprintCallable, Category = "Run|Character")
	void ClearSelectedCharacter();

	/** Soul 획득 시 호출. TotalSouls 누적 후 OnSoulCountChanged 브로드캐스트. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	void AddSouls(int32 Amount);

	/** Amount만큼 Soul 차감. 잔액 부족 시 false 반환. 성공 시 OnSoulCountChanged 브로드캐스트. */
	UFUNCTION(BlueprintCallable, Category = "Run")
	bool SpendSouls(int32 Amount);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	FORCEINLINE int32 GetTotalSouls() const { return RunState.TotalSouls; }

	UFUNCTION(BlueprintCallable, Category = "Run|Experience")
	void AddExperience(int32 Amount);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	FORCEINLINE int32 GetPlayerLevel() const { return RunState.PlayerLevel; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	FORCEINLINE int32 GetCurrentExperience() const { return RunState.CurrentExperience; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	FORCEINLINE int32 GetTotalExperience() const { return RunState.TotalExperience; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	int32 GetRequiredExperienceForCurrentLevel() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	bool IsAtMaxExperienceLevel() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Experience")
	FORCEINLINE UMA_ExperienceLevelDataAsset* GetExperienceLevelData() const { return ExperienceLevelData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Level Up Stat")
	FORCEINLINE UMA_LevelUpStatDataAsset* GetLevelUpStatData() const { return LevelUpStatData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Level Up Stat")
	FORCEINLINE int32 GetUnspentStatPoints() const { return RunState.UnspentStatPoints; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Level Up Stat")
	int32 GetLevelUpStatRank(FGameplayTag StatTag) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Level Up Stat")
	bool CanUpgradeLevelUpStat(FGameplayTag StatTag) const;

	UFUNCTION(BlueprintCallable, Category = "Run|Level Up Stat")
	bool TryUpgradeLevelUpStat(FGameplayTag StatTag);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	FORCEINLINE int32 GetCurseStack() const { return RunState.CurseStack; }

	UFUNCTION(BlueprintCallable, Category = "Run|Curse")
	void AddCurseStack(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Run|Curse")
	void AddCurseForRoomType(ERoomType RoomType);

	UFUNCTION(BlueprintCallable, Category = "Run|Curse")
	bool RollCurseEnhancement(FMA_RunCurseEnhancement& OutEnhancement);

	/** Soul 수량 변경 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run", meta = (ToolTip = "Soul 수량이 변경될 때 브로드캐스트됩니다. HUD의 Soul 표시 갱신에 사용합니다."))
	FOnSoulCountChanged OnSoulCountChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run|Experience", meta = (ToolTip = "경험치나 레벨이 변경될 때 브로드캐스트됩니다. HUD의 경험치 표시 갱신에 사용합니다."))
	FOnExperienceChanged OnExperienceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run|Experience", meta = (ToolTip = "플레이어 레벨이 올랐을 때 브로드캐스트됩니다."))
	FOnPlayerLevelChanged OnPlayerLevelChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run|Level Up Stat", meta = (ToolTip = "사용하지 않은 레벨업 Stat Point 수량이 변경될 때 브로드캐스트됩니다."))
	FOnLevelUpStatPointsChanged OnLevelUpStatPointsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run|Level Up Stat", meta = (ToolTip = "레벨업 묶음 스탯 랭크가 변경될 때 브로드캐스트됩니다."))
	FOnLevelUpStatsChanged OnLevelUpStatsChanged;

	/** 보상 수령 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run", meta = (ToolTip = "런 중 보상을 수령했을 때 브로드캐스트됩니다. HUD 보상 아이콘 추가에 사용합니다."))
	FOnRewardIconAdded OnRewardCollected;

	/** 태생 설정 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Origin", meta = (ToolTip = "태생이 설정되거나 변경될 때 브로드캐스트됩니다. HUD 태생 슬롯 갱신에 사용합니다."))
	FOnOriginChanged OnOriginChanged;

	/** 방 입장 확정 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run", meta = (ToolTip = "방 입장이 확정되어 RunState가 갱신된 직후 브로드캐스트됩니다."))
	FOnRoomEntered OnRoomEntered;

	/** 방 클리어 수 변경 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Run", meta = (ToolTip = "방 클리어 수가 변경될 때 브로드캐스트됩니다."))
	FOnRoomsClearedChanged OnRoomsClearedChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run|Curse", meta = (ToolTip = "저주 스택이 변경될 때 브로드캐스트됩니다."))
	FOnRunCurseStackChanged OnCurseStackChanged;

	/** 지정 클래스가 이미 수령된 보상인지 확인. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	bool IsRewardAlreadyCollected(TSoftClassPtr<AMA_RoomRewardActor> RewardClass) const;

	/** 지정 클래스가 Available Reward 후보에서 제외된 보상인지 확인. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	bool IsRewardUnavailable(TSoftClassPtr<AMA_RoomRewardActor> RewardClass) const;

	// ── 상태 조회 ─────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	FORCEINLINE FRunState& GetRunState() { return RunState; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Origin")
	FORCEINLINE bool HasOrigin() const { return RunState.OriginType != EMA_OriginType::None; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Origin")
	FORCEINLINE EMA_OriginType GetOriginType() const { return RunState.OriginType; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Origin")
	FORCEINLINE FGameplayTag GetOriginTag() const { return RunState.OriginTag; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Origin")
	FORCEINLINE FMA_RewardItemInfo GetOriginRewardInfo() const { return RunState.OriginRewardInfo; }

	/** 깊이 값으로 페이즈 계산. First≤9 / Second≤19 / Third≤29 / Fourth 30+. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	ERunPhase ResolvePhaseFromDepth(int32 Depth) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	bool HasVisitedRoom(FName RoomID) const;

	/** Initialize 시 로드된 RoomPoolData 반환. 재로딩 없이 캐시값 사용. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run")
	FORCEINLINE UMA_RoomPoolData* GetRoomPoolData() const { return RoomPoolData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Map")
	FORCEINLINE UMA_RunMapGenerationData* GetRunMapGenerationData() const { return RunMapGenerationData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Curse")
	FORCEINLINE UMA_RunCurseDataAsset* GetRunCurseData() const { return RunCurseData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Set")
	FORCEINLINE UMA_SetEffectDataAsset* GetSetEffectData() const { return SetEffectData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Exit Offer")
	FORCEINLINE UMA_RoomExitOfferGenerationData* GetRoomExitOfferGenerationData() const { return RoomExitOfferGenerationData; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Run|Gem")
	int32 GetGemRewardAmountForDepth(int32 Depth) const;

protected:
	bool GenerateRegionMap(int32 RegionIndex, int32 RegionStartDepth);
	bool FindRoomDefinitionByID(FName RoomID, FRoomDefinition& OutRoom) const;
	bool PickRoomDefinitionForDirectOffer(ERoomType RoomType, int32 Depth, FRoomDefinition& OutRoom, bool bAllowZeroWeightFallback = false);
	bool HasRoomDefinitionForDirectOffer(ERoomType RoomType, int32 Depth) const;
	FMA_RunMapNode* FindMutableMapNode(int32 NodeID);
	const FMA_RunMapNode* FindMapNode(int32 NodeID) const;

	/** UMA_RunSystemSettings에서 RoomPoolData 경로를 읽어 동기 로드. */
	bool LoadRoomPoolData();

	/** UMA_RunSystemSettings에서 RunMapGenerationData 경로를 읽어 동기 로드. */
	bool LoadRunMapGenerationData();

	/** UMA_RunSystemSettings에서 RoomExitOfferGenerationData 경로를 읽어 동기 로드. 비어 있으면 C++ 기본 설정을 사용한다. */
	bool LoadRoomExitOfferGenerationData();

	/** UMA_RunSystemSettings에서 RunCurseData 경로를 읽어 동기 로드. 비어 있으면 저주 강화 판정은 비활성화된다. */
	bool LoadRunCurseData();

	/** UMA_RunSystemSettings에서 ExperienceLevelData 경로를 읽어 동기 로드. 비어 있으면 최대 레벨 1로 처리된다. */
	bool LoadExperienceLevelData();

	/** UMA_RunSystemSettings에서 LevelUpStatData 경로를 읽어 동기 로드. 비어 있으면 레벨업 스탯 투자는 비활성화된다. */
	bool LoadLevelUpStatData();

	/** UMA_RunSystemSettings에서 SetEffectData 경로를 읽어 동기 로드. 비어 있어도 런 진행은 가능하다. */
	bool LoadSetEffectData();

	void SetSelectedCharacterInternal(UMA_CharacterSelectionData* CharacterData, bool bEffectsApplied);
	void AccumulateSetTokensFromReward(TSoftClassPtr<AMA_RoomRewardActor> RewardClass, AMA_CharacterBase* Character);
	void AccumulateSetTokens(const TMap<FGameplayTag, int32>& SetTokens, const FString& RewardDebugName, AMA_CharacterBase* Character);
	void ApplyUnlockedSetEffectTiers(FGameplayTag TokenTag, int32 OldCount, int32 NewCount, AMA_CharacterBase* Character);
	bool ApplySetEffectTierPayload(FGameplayTag PayloadTokenTag, int32 PayloadCount, AMA_CharacterBase* Character);
	void PlaySetEffectTierFeedback(FGameplayTag SetTokenTag, const FMA_SetEffectTier& Tier, AMA_CharacterBase* Character);
	void RecordExitOffers(const TArray<FMA_RoomExitOffer>& Offers);
	bool ShouldForceBossOffer(int32 NextDepth) const;
	bool ShouldForceRegionStartOffer(int32 NextDepth) const;
	int32 GetCurrentRegionBossDepth() const;
	void AdvanceToNextDirectRegion();
	int32 ResolveRequiredExperienceForLevel(int32 Level) const;
	bool IsMaxExperienceLevel(int32 Level) const;
	void BroadcastExperienceChanged();
	void AddLevelUpStatPoints(int32 Amount);
	bool ApplyLevelUpStatPayloads(const FMA_LevelUpStatEntry& Entry, AMA_CharacterBase* Character);
	void QueuePlayerLevelUpMessage(int32 NewLevel) const;

	UPROPERTY(BlueprintReadOnly, Category = "Run", meta = (ToolTip = "현재 런에서 사용할 룸 풀 데이터입니다. RunSystemSettings에서 로드됩니다."))
	TObjectPtr<UMA_RoomPoolData> RoomPoolData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Map", meta = (ToolTip = "노드 맵 생성에 사용할 데이터입니다. 직접 출구 후보 방식이 실패하거나 지도 UI를 사용할 때 참조합니다."))
	TObjectPtr<UMA_RunMapGenerationData> RunMapGenerationData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Exit Offer", meta = (ToolTip = "Hades식 출구 후보 생성 규칙 데이터입니다. 비어 있으면 C++ 기본 설정을 사용합니다."))
	TObjectPtr<UMA_RoomExitOfferGenerationData> RoomExitOfferGenerationData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Curse", meta = (ToolTip = "런 저주 강화 규칙 데이터입니다. 비어 있으면 저주 강화 판정은 비활성화됩니다."))
	TObjectPtr<UMA_RunCurseDataAsset> RunCurseData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Experience", meta = (ToolTip = "플레이어 레벨별 필요 경험치 데이터입니다."))
	TObjectPtr<UMA_ExperienceLevelDataAsset> ExperienceLevelData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Level Up Stat", meta = (ToolTip = "레벨업 Stat Point 투자 스탯 데이터입니다."))
	TObjectPtr<UMA_LevelUpStatDataAsset> LevelUpStatData;

	UPROPERTY(BlueprintReadOnly, Category = "Run|Set", meta = (ToolTip = "Reward Token 누적량에 따라 적용할 세트 효과 규칙 데이터입니다."))
	TObjectPtr<UMA_SetEffectDataAsset> SetEffectData;

	UPROPERTY(meta = (ToolTip = "현재 런의 노드 맵을 생성하고 관리하는 런타임 객체입니다."))
	TObjectPtr<UMA_RunMapGenerator> RunMapGenerator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run", meta = (ToolTip = "현재 런의 영속 상태입니다. 시드, Depth, 방문 기록, 보상 기록, 출구 제안 카운트를 포함합니다."))
	FRunState RunState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Character", meta = (ToolTip = "현재 런에서 선택된 캐릭터 데이터입니다. Start 방 선택 결과나 기본 캐릭터 설정으로 갱신됩니다."))
	TObjectPtr<UMA_CharacterSelectionData> SelectedCharacterData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Character", meta = (ToolTip = "선택된 캐릭터 효과가 현재 플레이어에게 이미 적용되었는지 여부입니다. 중복 적용 방지에 사용합니다."))
	bool bSelectedCharacterEffectsApplied = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run|Map", meta = (ToolTip = "현재 지역의 생성된 노드 맵 데이터입니다. 지도 UI와 노드 선택 판정에 사용합니다."))
	FMA_RunMapData RunMapData;

	/** 재현 가능한 룸 선택을 위한 시드 기반 랜덤 스트림. */
	FRandomStream RandomStream;
};
