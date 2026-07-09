#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_RoomAnchor.generated.h"

class USceneComponent;
class UArrowComponent;
class AMA_RoomChoicePortal;
class AMA_EnemySpawnArea;

/** NPC 스폰 포인트. SpawnTag로 FNPCSpawnEntry와 매칭. */
USTRUCT(BlueprintType)
struct FNPCSpawnPoint
{
	GENERATED_BODY()

	/** FNPCSpawnEntry.SpawnPointTag와 매칭되는 식별자. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|NPC", meta = (ToolTip = "NPC 스폰 데이터의 SpawnPointTag와 매칭할 NPC 스폰 위치 식별자입니다."))
	FName SpawnTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|NPC", meta = (ToolTip = "이 NPC 스폰 포인트가 사용할 ArrowComponent입니다. 위치와 회전이 스폰 Transform으로 사용됩니다."))
	TObjectPtr<UArrowComponent> Arrow = nullptr;
};

/**
 * 서브레벨마다 배치되는 룸 정보 액터.
	 * RoomStreamingSubsystem이 레벨 로드 후 이 액터를 탐색해 GameMode에 전달.
	 *
	 * - EntryPoint: 단일 입구 위치. 노드 기반 이동에서는 이전 방향을 사용하지 않는다.
	 * - EnemySpawnAreas: 웨이브 적 랜덤 스폰 영역.
	 * - NPCSpawnPoints: NPC 스폰 위치. FNPCSpawnEntry.SpawnPointTag로 선택됨.
	 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomAnchor : public AActor
{
	GENERATED_BODY()

public:
	AMA_RoomAnchor();

	/** 단일 입구 Transform 반환. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Room")
	FTransform GetEntryTransform() const;

	/**
	 * 현재 방의 EnemySpawnAreas에서 랜덤 스폰 Transform 반환.
	 * Area가 없거나 모든 Area에서 유효 위치를 찾지 못하면 RoomAnchor 중심 위치를 반환한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Room|Combat")
	FTransform GetRandomEnemySpawnTransform(
		const AActor* AvoidActor = nullptr,
		float MinDistanceFromAvoidActor = 0.f,
		float MaxDistanceFromAvoidActor = 0.f) const;

	/**
	 * SpawnTag와 일치하는 NPC 스폰 포인트 Transform 반환.
	 * None이거나 일치하는 항목이 없으면 RoomAnchor 중심 위치 반환.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Room|NPC")
	FTransform GetNPCSpawnTransformByTag(FName SpawnTag) const;

	/** Hades식 출구 후보 포탈 목록. 배열 순서가 후보 할당 순서다. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Room|Portal")
	TArray<AMA_RoomChoicePortal*> GetExitChoicePortalsOrdered() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room Setup", meta = (ToolTip = "RoomAnchor의 루트 컴포넌트입니다. 방 기준 좌표와 자동 포탈 정렬 기준으로 사용됩니다."))
	TObjectPtr<USceneComponent> RootComp;

	/** 노드 기반 이동에서 사용하는 단일 입구. 레벨/BP에 배치한 ArrowComponent를 지정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room Setup", meta = (ToolTip = "플레이어가 이 방에 입장할 때 배치될 단일 입구 위치입니다. ArrowComponent의 Transform을 사용합니다."))
	TObjectPtr<UArrowComponent> EntryPoint;

	/** 전투 웨이브 적을 랜덤 배치할 스플라인 기반 스폰 영역 목록. 스폰 시 랜덤 순서로 순회하며 가능한 위치를 찾는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room Setup", meta = (ToolTip = "전투 웨이브 적을 랜덤 배치할 스플라인 기반 스폰 영역 목록입니다. 여러 영역을 랜덤 순서로 시도하며, 모두 실패하면 Anchor 중심으로 fallback합니다."))
	TArray<TObjectPtr<AMA_EnemySpawnArea>> EnemySpawnAreas;

	/** NPC 스폰 포인트 목록. 인덱스 옆에 SpawnTag 이름이 표시됨. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room Setup", meta = (TitleProperty = "SpawnTag", ToolTip = "Event 방 등에서 NPC를 배치할 스폰 포인트 목록입니다. SpawnTag로 NPC 스폰 데이터와 매칭됩니다."))
	TArray<FNPCSpawnPoint> NPCSpawnPoints;

	/**
	 * 방 클리어 후 열릴 선택 포탈 목록. 비워두면 GameMode가 같은 레벨의 MA_RoomChoicePortal을 찾아
	 * RoomAnchor 기준 좌/우 위치로 자동 정렬한다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room Setup", meta = (ToolTip = "방 클리어 후 열릴 Hades식 선택 포탈 목록입니다. 배열 순서대로 출구 후보가 할당되며, 비워두면 GameMode가 같은 레벨의 RoomChoicePortal을 찾아 RoomAnchor 기준 좌/우 위치로 자동 정렬합니다."))
	TArray<TObjectPtr<AMA_RoomChoicePortal>> ExitChoicePortals;
};
