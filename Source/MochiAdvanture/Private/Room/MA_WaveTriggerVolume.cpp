#include "Room/MA_WaveTriggerVolume.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "GameMode/MA_RunGameMode.h"

AMA_WaveTriggerVolume::AMA_WaveTriggerVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(200.f, 200.f, 200.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(TriggerBox);
}

void AMA_WaveTriggerVolume::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMA_WaveTriggerVolume::HandleOverlap);

	// GameMode의 OnWaveReadyToTrigger 구독
	AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>();
	if (!GM)
	{
		UE_LOG(LogTemp, Error, TEXT("[WaveTriggerVolume] BeginPlay: RunGameMode를 찾을 수 없습니다 (%s). 웨이브 트리거가 동작하지 않습니다."), *GetName());
	}
	else
	{
		GM->OnWaveReadyToTrigger.AddDynamic(this, &AMA_WaveTriggerVolume::HandleWaveReadyToTrigger);

		// 레벨 로드 타이밍에 따라 이미 대기 중일 수 있으므로 즉시 체크
		const int32 PendingIndex = GM->GetPendingTriggerWaveIndex();
		if (PendingIndex == TriggerWaveIndex)
		{
			bActive = true;
			OnTriggerActivated(PendingIndex, GM->GetTotalWaveCount());
		}
	}
}

void AMA_WaveTriggerVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>())
	{
		GM->OnWaveReadyToTrigger.RemoveDynamic(this, &AMA_WaveTriggerVolume::HandleWaveReadyToTrigger);
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_WaveTriggerVolume::HandleWaveReadyToTrigger(int32 PendingWaveIndex, int32 TotalWaves)
{
	if (TriggerWaveIndex != PendingWaveIndex)
	{
		return;
	}

	bActive = true;
	OnTriggerActivated(PendingWaveIndex, TotalWaves);
}

void AMA_WaveTriggerVolume::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bActive)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		return;
	}

	AMA_RunGameMode* GM = GetWorld()->GetAuthGameMode<AMA_RunGameMode>();
	if (!IsValid(GM))
	{
		return;
	}

	bActive = false;
	OnTriggerDeactivated();
	GM->RequestNextWave();
}
