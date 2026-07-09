#include "GameMode/MA_BootStrapper.h"

#include "Subsystem/MA_RoomStreamingSubsystem.h"

AMA_BootStrapper::AMA_BootStrapper()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMA_BootStrapper::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStartRun)
	{
		StartRun();
	}
}

void AMA_BootStrapper::StartRun()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	const int32 ResolvedSeed = bRandomSeed ? FMath::RandRange(0, INT32_MAX - 1) : Seed;
	UE_LOG(LogTemp, Warning, TEXT("Seed : %d"), ResolvedSeed);

	UMA_RoomStreamingSubsystem* StreamingSubsystem = World->GetSubsystem<UMA_RoomStreamingSubsystem>();
	if (!StreamingSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[BootStrapper] StartRun: RoomStreamingSubsystem을 찾을 수 없습니다. World Subsystem이 정상 등록되어 있는지 확인하세요."));
		return;
	}

	StreamingSubsystem->StartRunAndLoadFirstRoom(ResolvedSeed);
}