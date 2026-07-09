// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_RoomTransitionCleanupInterface.generated.h"

// This class does not need to be modified.
/**
 * 스폰액터로 소환 된 액터는 이 인터페이스를 가지고 있어야함!!!!!!!!!!
 */
UINTERFACE()
class UMA_RoomTransitionCleanupInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MOCHIADVANTURE_API IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void HandleRoomTransitionCleanup();
};
