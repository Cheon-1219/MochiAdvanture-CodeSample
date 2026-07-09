#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_RoomClearCleanupInterface.generated.h"

/**
 * 룸 클리어 직후, 보상 UI가 열리기 전에 정리되어야 하는 전투 잔여 액터용 인터페이스.
 * NPC처럼 방 전환 때까지 유지되어야 하는 액터는 이 인터페이스를 구현하지 않는다.
 */
UINTERFACE()
class UMA_RoomClearCleanupInterface : public UInterface
{
	GENERATED_BODY()
};

class MOCHIADVANTURE_API IMA_RoomClearCleanupInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void HandleRoomClearCleanup();
};
