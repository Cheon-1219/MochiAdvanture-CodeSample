#include "Room/MA_RoomExitPortal.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/MA_RoomStreamingSubsystem.h"

AMA_RoomExitPortal::AMA_RoomExitPortal()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(80.f, 80.f, 120.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(TriggerBox);

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	MeshComp->SetupAttachment(TriggerBox);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMA_RoomExitPortal::BeginPlay()
{
	Super::BeginPlay();
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMA_RoomExitPortal::HandleOverlap);
	OnPortalLocked();
}

void AMA_RoomExitPortal::Unlock()
{
	if (bUnlocked)
	{
		return;
	}

	bUnlocked = true;

	UWorld* World = GetWorld();
	if (IsValid(World) && UnlockedPortalVisualClass && !IsValid(SpawnedUnlockedPortalVisual))
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = GetInstigator();
		SpawnParams.OverrideLevel = GetLevel();
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		SpawnedUnlockedPortalVisual = World->SpawnActor<AActor>(
			UnlockedPortalVisualClass,
			GetActorTransform(),
			SpawnParams);

		if (IsValid(SpawnedUnlockedPortalVisual))
		{
			SpawnedUnlockedPortalVisual->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
			SpawnedUnlockedPortalVisual->SetActorRelativeTransform(UnlockedPortalVisualRelativeTransform);
		}
	}

	OnPortalUnlocked();
}

void AMA_RoomExitPortal::LockPortal()
{
	bUnlocked = false;
	bTransitionTriggered = false;
	OnPortalLocked();
}

void AMA_RoomExitPortal::HandleOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/, const FHitResult& /*SweepResult*/)
{
	if (!bUnlocked || bTransitionTriggered)
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		return;
	}

	UMA_RoomStreamingSubsystem* StreamingSubsystem = GetWorld()->GetSubsystem<UMA_RoomStreamingSubsystem>();
	if (!IsValid(StreamingSubsystem))
	{
		return;
	}

	if (StartPortalTransition())
	{
		bTransitionTriggered = true;
	}
}

bool AMA_RoomExitPortal::StartPortalTransition()
{
	UMA_RoomStreamingSubsystem* StreamingSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UMA_RoomStreamingSubsystem>() : nullptr;
	return IsValid(StreamingSubsystem)
		&& StreamingSubsystem->StartMapSelectionTransition(/*bIsFirstRoom=*/false);
}
