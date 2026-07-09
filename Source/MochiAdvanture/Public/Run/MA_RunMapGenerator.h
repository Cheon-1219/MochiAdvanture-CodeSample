#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Run/MA_RunMapTypes.h"
#include "MA_RunMapGenerator.generated.h"

class UMA_RoomPoolData;
class UMA_RunMapGenerationData;

UCLASS()
class MOCHIADVANTURE_API UMA_RunMapGenerator : public UObject
{
	GENERATED_BODY()

public:
	bool GenerateMap(
		const UMA_RunMapGenerationData* Config,
		const UMA_RoomPoolData* RoomPool,
		int32 Seed,
		int32 ActIndex,
		int32 RegionIndex,
		int32 RegionStartDepth,
		const TSet<FName>& UsedUniqueRoomIDs,
		FName PreviousLevelName,
		FMA_RunMapData& OutMap);
};
