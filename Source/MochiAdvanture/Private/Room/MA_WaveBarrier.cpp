#include "Room/MA_WaveBarrier.h"

#include "GameMode/MA_RunGameMode.h"

AMA_WaveBarrier::AMA_WaveBarrier()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootComp);
}

void AMA_WaveBarrier::BeginPlay()
{
	Super::BeginPlay();

	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnWaveStarted.AddDynamic(this, &AMA_WaveBarrier::HandleWaveStarted);
		GM->OnWaveEnded.AddDynamic(this, &AMA_WaveBarrier::HandleWaveEnded);
	}
}

void AMA_WaveBarrier::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnWaveStarted.RemoveDynamic(this, &AMA_WaveBarrier::HandleWaveStarted);
		GM->OnWaveEnded.RemoveDynamic(this, &AMA_WaveBarrier::HandleWaveEnded);
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_WaveBarrier::HandleWaveStarted(int32 WaveIndex, int32 TotalWaves)
{
	if (CloseOnWaveIndex == -1 || CloseOnWaveIndex != WaveIndex)
	{
		return;
	}

	OnBarrierClosed(WaveIndex, TotalWaves);
}

void AMA_WaveBarrier::HandleWaveEnded(int32 WaveIndex, int32 TotalWaves)
{
	if (OpenOnWaveIndex == -1 || OpenOnWaveIndex != WaveIndex)
	{
		return;
	}

	OnBarrierOpened(WaveIndex, TotalWaves);
}
