#pragma once

#include "CoreMinimal.h"
#include "Room/MA_RoomPoolData.h"
#include "MA_RunMapTypes.generated.h"

UENUM(BlueprintType)
enum class EMA_RunMapNodeState : uint8
{
	Locked,
	Reachable,
	Visited,
	Current,
	Cleared,
	Boss
};

USTRUCT(BlueprintType)
struct FMA_RunMapNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NodeID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FloorIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColumnIndex = 0;

	/** Run-wide depth represented by this node. Region 0 uses 0..14 by default, next region starts at 15. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 AbsoluteDepth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERoomType RoomType = ERoomType::Combat;

	/** Fixed during map generation so the UI and streamed room cannot diverge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RoomID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D Position2D = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> ConnectedNodeIDs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IncomingNodeIDs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bVisited = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCleared = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bReachable = false;
};

USTRUCT(BlueprintType)
struct FMA_RunMapData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FMA_RunMapNode> Nodes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentNodeID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BossNodeID = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ActIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RegionIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RegionStartDepth = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Seed = 0;
};
