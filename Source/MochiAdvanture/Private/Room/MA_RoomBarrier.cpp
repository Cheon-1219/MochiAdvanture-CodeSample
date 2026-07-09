#include "Room/MA_RoomBarrier.h"

#include "GameMode/MA_RunGameMode.h"

AMA_RoomBarrier::AMA_RoomBarrier()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootComp);
}

void AMA_RoomBarrier::BeginPlay()
{
	Super::BeginPlay();

	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnExitPortalsUnlocked.AddDynamic(this, &AMA_RoomBarrier::HandleExitPortalsUnlocked);
		GM->OnRoomTransitionStarted.AddDynamic(this, &AMA_RoomBarrier::HandleRoomTransitionStarted);

		if (GM->AreExitPortalsUnlocked())
		{
			HandleExitPortalsUnlocked();
		}
	}
}

void AMA_RoomBarrier::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnExitPortalsUnlocked.RemoveDynamic(this, &AMA_RoomBarrier::HandleExitPortalsUnlocked);
		GM->OnRoomTransitionStarted.RemoveDynamic(this, &AMA_RoomBarrier::HandleRoomTransitionStarted);
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_RoomBarrier::HandleExitPortalsUnlocked()
{
	OnExitPortalsUnlocked();
	OnRoomCleared();
	OnRewardCollected();
}

void AMA_RoomBarrier::HandleRoomTransitionStarted(FName /*NextLevelName*/)
{
	OnExitPortalsEntered();
}
