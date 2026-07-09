#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_SealedRoomGateInterface.generated.h"

UINTERFACE(BlueprintType)
class MOCHIADVANTURE_API UMA_SealedRoomGateInterface : public UInterface
{
	GENERATED_BODY()
};

class MOCHIADVANTURE_API IMA_SealedRoomGateInterface
{
	GENERATED_BODY()

public:
	/** SealedRoomManager가 선택 완료 후 호출한다. 실제 문 열림/충돌 제거/연출은 구현 BP에서 처리한다. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Sealed Room")
	void OpenSealedRoomGate();
};
