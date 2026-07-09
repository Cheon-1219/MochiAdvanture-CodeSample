// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/AIModule/Classes/AIController.h"
#include "TimerManager.h"
#include "MA_AIControllerBase.generated.h"

class AMA_AICharacterBase;
class UBehaviorTree;

UCLASS()
class MOCHIADVANTURE_API AMA_AIControllerBase : public AAIController
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AMA_AIControllerBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	void RunPendingBehaviorTree();
	
	// void InitializeController();
	
	// virtual void UpdateControlRotation(float DeltaTime, bool bUpdatePawn = true) override;

private:
	FTimerHandle BehaviorTreeStartDelayTimerHandle;

	UPROPERTY()
	TObjectPtr<AMA_AICharacterBase> PendingBehaviorTreePawn;

	UPROPERTY()
	TObjectPtr<UBehaviorTree> PendingBehaviorTree;
};
