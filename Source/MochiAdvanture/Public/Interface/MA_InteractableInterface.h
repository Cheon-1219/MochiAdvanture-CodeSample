#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_InteractableInterface.generated.h"

class AMA_CharacterBase;

UINTERFACE(MinimalAPI, Blueprintable)
class UMA_InteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * E키 상호작용이 가능한 액터의 인터페이스.
 * 플레이어가 범위에 진입해 E키를 누르면 OnInteractTriggered가 호출된다.
 */
class MOCHIADVANTURE_API IMA_InteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Interact")
	void OnInteractTriggered(AMA_CharacterBase* Player);
};
