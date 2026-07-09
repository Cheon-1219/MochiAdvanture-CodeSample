// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/MA_AIControllerBase.h"

#include "AI/MA_AICharacterBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AMA_AIControllerBase::AMA_AIControllerBase()
{
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AMA_AIControllerBase::BeginPlay()
{
	Super::BeginPlay();
}

void AMA_AIControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	GetWorldTimerManager().ClearTimer(BehaviorTreeStartDelayTimerHandle);
	PendingBehaviorTreePawn = nullptr;
	PendingBehaviorTree = nullptr;

	AMA_AICharacterBase* Chara = Cast<AMA_AICharacterBase>(InPawn);
	if (!Chara)
	{
		UE_LOG(LogTemp, Error, TEXT("[AIController] OnPossess: Pawn이 AMA_AICharacterBase가 아닙니다 — %s"), InPawn ? *InPawn->GetName() : TEXT("NULL"));
		return;
	}

	UBehaviorTree* BT = Chara->GetBehaviorTree();
	if (!BT)
	{
		UE_LOG(LogTemp, Error, TEXT("[AIController] OnPossess: BehaviorTree가 NULL입니다 (%s). Blueprint에서 BehaviorTree를 설정하세요."), *Chara->GetName());
		return;
	}

	const float StartDelay = Chara->GetBehaviorTreeStartDelay();
	if (StartDelay <= 0.f)
	{
		RunBehaviorTree(BT);
		return;
	}

	PendingBehaviorTreePawn = Chara;
	PendingBehaviorTree = BT;
	GetWorldTimerManager().SetTimer(
		BehaviorTreeStartDelayTimerHandle,
		this,
		&AMA_AIControllerBase::RunPendingBehaviorTree,
		StartDelay,
		false);
}

void AMA_AIControllerBase::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(BehaviorTreeStartDelayTimerHandle);
	PendingBehaviorTreePawn = nullptr;
	PendingBehaviorTree = nullptr;

	Super::OnUnPossess();
}

void AMA_AIControllerBase::RunPendingBehaviorTree()
{
	AMA_AICharacterBase* Chara = PendingBehaviorTreePawn;
	UBehaviorTree* BT = PendingBehaviorTree;
	PendingBehaviorTreePawn = nullptr;
	PendingBehaviorTree = nullptr;

	if (!IsValid(Chara) || GetPawn() != Chara)
	{
		return;
	}

	if (!BT)
	{
		return;
	}

	RunBehaviorTree(BT);
}

// void AMA_AIControllerBase::InitializeController()
// {
// 	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
// 	{
// 		{
// 			Blackboard->SetValueAsObject(TEXT("TargetActor"), PlayerPawn);
// 		}
// 	}
// }

// 회전 제어는 Blackboard에서 처리할 것임!
// void AMA_AIControllerBase::UpdateControlRotation(float DeltaTime, bool bUpdatePawn)
// {	
// 	FGameplayTagContainer BlockRotateTags;
// 	BlockRotateTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("AI.State.Frozen")));
// 	BlockRotateTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("AI.State.Stun")));
// 	
// 	if (Chara->HasAnyAITags(BlockRotateTags))
// 	{
// 		return;
// 	}
// 	
// 	Super::UpdateControlRotation(DeltaTime, bUpdatePawn);
// }
