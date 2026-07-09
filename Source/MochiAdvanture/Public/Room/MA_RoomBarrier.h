#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_RoomBarrier.generated.h"

/**
 * Placed room barrier actor that listens for AMA_RunGameMode::OnExitPortalsUnlocked.
 * Implement OnExitPortalsUnlocked in Blueprint to open or disable the barrier.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomBarrier : public AActor
{
	GENERATED_BODY()

public:
	AMA_RoomBarrier();

	UFUNCTION(BlueprintImplementableEvent, Category = "Room|Barrier")
	void OnExitPortalsUnlocked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Room|Barrier")
	void OnExitPortalsEntered();

	UFUNCTION(BlueprintImplementableEvent, Category = "Room|Barrier", meta = (DeprecatedFunction, DeprecationMessage = "Use OnExitPortalsUnlocked instead."))
	void OnRoomCleared();

	UFUNCTION(BlueprintImplementableEvent, Category = "Room|Barrier", meta = (DeprecatedFunction, DeprecationMessage = "Use OnExitPortalsUnlocked instead."))
	void OnRewardCollected();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleExitPortalsUnlocked();

	UFUNCTION()
	void HandleRoomTransitionStarted(FName NextLevelName);

	UPROPERTY()
	TObjectPtr<class USceneComponent> RootComp;
};
