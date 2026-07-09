#include "Room/MA_RoomPressureGhost.h"

#include "Components/SceneComponent.h"
#include "Contents/MA_DamageOverTimeActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "Utility/MA_DamageTargetPolicy.h"

AMA_RoomPressureGhost::AMA_RoomPressureGhost()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	NiagaraComponent->SetupAttachment(SceneRoot);
	NiagaraComponent->SetAutoActivate(true);
}

void AMA_RoomPressureGhost::BeginPlay()
{
	Super::BeginPlay();

	InitializeTarget();
	SpawnContactDamageActor();
}

void AMA_RoomPressureGhost::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(TargetActor))
	{
		InitializeTarget();
		if (!IsValid(TargetActor))
		{
			return;
		}
	}

	const FVector ToTarget = TargetActor->GetActorLocation() - GetActorLocation();
	const FVector DesiredDirection = ToTarget.GetSafeNormal();
	if (!DesiredDirection.IsNearlyZero())
	{
		Velocity += DesiredDirection * Acceleration * DeltaTime;
		Velocity = Velocity.GetClampedToMaxSize(MaxSpeed);
	}

	SetActorLocation(GetActorLocation() + Velocity * DeltaTime);

	if (!Velocity.IsNearlyZero())
	{
		SetActorRotation(Velocity.Rotation());
	}
}

void AMA_RoomPressureGhost::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyContactDamageActor();
	Super::EndPlay(EndPlayReason);
}

void AMA_RoomPressureGhost::HandleRoomTransitionCleanup_Implementation()
{
	Destroy();
}

void AMA_RoomPressureGhost::HandleRoomClearCleanup_Implementation()
{
	Destroy();
}

void AMA_RoomPressureGhost::InitializeTarget()
{
	AActor* PlayerActor = UGameplayStatics::GetPlayerCharacter(this, 0);
	TargetActor = PlayerActor;
}

void AMA_RoomPressureGhost::SpawnContactDamageActor()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = GetInstigator();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	TSubclassOf<AMA_DamageOverTimeActor> DamageActorClass = ContactDamageActorClass;
	if (!DamageActorClass)
	{
		DamageActorClass = AMA_DamageOverTimeActor::StaticClass();
	}

	ContactDamageActor = World->SpawnActor<AMA_DamageOverTimeActor>(
		DamageActorClass,
		GetActorTransform(),
		SpawnParams
	);

	if (!IsValid(ContactDamageActor))
	{
		return;
	}

	ContactDamageActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	ContactDamageActor->AddIgnoredActor(this);
	ContactDamageActor->InitializeDamageOverTime(
		ContactDamage,
		ContactDamageInterval,
		ContactDamageRadius,
		/*InDuration=*/0.f,
		ContactDamageTypeClass,
		EMADamageTargetPolicy::EnemyProjectileTargets
	);
}

void AMA_RoomPressureGhost::DestroyContactDamageActor()
{
	if (IsValid(ContactDamageActor))
	{
		ContactDamageActor->Destroy();
		ContactDamageActor = nullptr;
	}
}
