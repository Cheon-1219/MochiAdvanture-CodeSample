#include "Contents/MA_SoulPickup.h"

#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Components/SphereComponent.h"
#include "GameMode/MA_RunGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

AMA_SoulPickup::AMA_SoulPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	OverlapSphere = CreateDefaultSubobject<USphereComponent>(TEXT("OverlapSphere"));
	SetRootComponent(OverlapSphere);
	OverlapSphere->SetSphereRadius(BaseOverlapSphereRadius);
	OverlapSphere->SetCollisionProfileName(TEXT("Soul"));

	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	NiagaraComponent->SetupAttachment(OverlapSphere);
	NiagaraComponent->SetAutoActivate(true);
}

void AMA_SoulPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (OverlapSphere)
	{
		OverlapSphere->SetSphereRadius(BaseOverlapSphereRadius);
	}
}

void AMA_SoulPickup::BeginPlay()
{
	Super::BeginPlay();

	ApplySoulScale();

	OverlapSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_SoulPickup::OnSphereOverlap);

	if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->OnWaveEnded.AddDynamic(this, &AMA_SoulPickup::StartAttracting);
	}
}

void AMA_SoulPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bBursting)
	{
		BurstElapsed += DeltaTime;
		const float Alpha = BurstDuration > KINDA_SMALL_NUMBER
			? FMath::Clamp(BurstElapsed / BurstDuration, 0.f, 1.f)
			: 1.f;
		const float EasedAlpha = 1.f - FMath::Square(1.f - Alpha);
		SetActorLocation(FMath::Lerp(BurstStartLocation, BurstTargetLocation, EasedAlpha));

		if (Alpha >= 1.f)
		{
			bBursting = false;
			if (PendingAttractDelay <= 0.f)
			{
				StartAttractingToPlayer();
			}
			else
			{
				bWaitingToAttract = true;
			}
		}
		return;
	}

	if (bWaitingToAttract)
	{
		PendingAttractDelay -= DeltaTime;
		if (PendingAttractDelay <= 0.f)
		{
			bWaitingToAttract = false;
			StartAttractingToPlayer();
		}
		return;
	}

	if (!bAttracting) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!Player) return;

	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Distance = ToPlayer.Size();

	if (Distance <= CollectRadius)
	{
		RequestCollect();
		return;
	}

	const FVector Direction = ToPlayer / Distance;
	const float CurrentSpeed = CurrentVelocity.Size() + AttractAcceleration * DeltaTime;
	CurrentVelocity = Direction * CurrentSpeed;
	SetActorLocation(GetActorLocation() + CurrentVelocity * DeltaTime);
}

void AMA_SoulPickup::SetSoulAmount(int32 NewSoulAmount)
{
	SoulAmount = FMath::Max(0, NewSoulAmount);
	ApplySoulScale();
}

void AMA_SoulPickup::StartAttractingToPlayer()
{
	if (bCollectionRequested)
	{
		return;
	}

	if (bBursting)
	{
		PendingAttractDelay = FMath::Max(0.f, PendingAttractDelay);
		return;
	}

	bBursting = false;
	bWaitingToAttract = false;
	bAttracting = true;
	CurrentVelocity = FVector::ZeroVector;
	SetActorTickEnabled(true);
}

void AMA_SoulPickup::LaunchBurstThenAttract(FVector BurstOffset, float InBurstDuration, float AttractDelay)
{
	if (bCollectionRequested)
	{
		return;
	}

	BurstStartLocation = GetActorLocation();
	BurstTargetLocation = BurstStartLocation + BurstOffset;
	BurstDuration = FMath::Max(0.f, InBurstDuration);
	BurstElapsed = 0.f;
	PendingAttractDelay = FMath::Max(0.f, AttractDelay);
	bAttracting = false;
	CurrentVelocity = FVector::ZeroVector;

	if (BurstDuration <= 0.f)
	{
		SetActorLocation(BurstTargetLocation);
		if (PendingAttractDelay <= 0.f)
		{
			StartAttractingToPlayer();
		}
		else
		{
			bBursting = false;
			bWaitingToAttract = true;
			SetActorTickEnabled(true);
		}
		return;
	}

	bBursting = true;
	bWaitingToAttract = false;
	SetActorTickEnabled(true);
}

void AMA_SoulPickup::StartAttracting(int32 WaveIndex, int32 TotalWaves)
{
	StartAttractingToPlayer();
}

void AMA_SoulPickup::Collect_Implementation()
{
	if (bCollectionFinalized)
	{
		return;
	}

	bCollectionRequested = true;
	bCollectionFinalized = true;
	DisablePickupInteraction();

	PlayCollectEffects();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>())
		{
			RunSub->AddSouls(SoulAmount);
		}
	}

	if (NiagaraComponent)
	{
		NiagaraComponent->Deactivate();
	}

	if (CollectDestroyDelay <= 0.f)
	{
		Destroy();
	}
	else
	{
		SetLifeSpan(CollectDestroyDelay);
	}
}

float AMA_SoulPickup::CalculateSoulVisualScale() const
{
	const float Range = ScaleMaxSoulAmount - ScaleMinSoulAmount;
	const float Alpha = FMath::IsNearlyZero(Range)
		? 1.f
		: FMath::Clamp((static_cast<float>(SoulAmount) - ScaleMinSoulAmount) / Range, 0.f, 1.f);

	return FMath::Lerp(MinSoulVisualScale, MaxSoulVisualScale, Alpha);
}

void AMA_SoulPickup::ApplySoulScale()
{
	const float Scale = CalculateSoulVisualScale();

	if (OverlapSphere)
	{
		OverlapSphere->SetSphereRadius(BaseOverlapSphereRadius * Scale);
	}

	if (!NiagaraComponent)
	{
		return;
	}

	if (NiagaraSystemHasFloatParameter(NiagaraComponent->GetAsset(), FName("Scale")))
	{
		NiagaraComponent->SetVariableFloat(FName("Scale"), Scale);
	}
	else
	{
		NiagaraComponent->SetRelativeScale3D(FVector(Scale));
	}
}

bool AMA_SoulPickup::NiagaraSystemHasFloatParameter(UNiagaraSystem* NiagaraSystem, FName ParameterName) const
{
	if (!NiagaraSystem)
	{
		return false;
	}

	TArray<FNiagaraVariable> ExposedParams;
	NiagaraSystem->GetExposedParameters().GetParameters(ExposedParams);
	return ExposedParams.ContainsByPredicate([ParameterName](const FNiagaraVariable& Var)
	{
		const FString Name = Var.GetName().ToString();
		return Name == ParameterName.ToString()
			|| Name == FString::Printf(TEXT("User.%s"), *ParameterName.ToString());
	});
}

void AMA_SoulPickup::PlayCollectEffects() const
{
	const FVector Location = GetActorLocation();

	if (CollectVFX)
	{
		const float Scale = CalculateSoulVisualScale();
		const bool bHasScaleParameter = NiagaraSystemHasFloatParameter(CollectVFX, FName("Scale"));
		UNiagaraComponent* CollectVFXComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			CollectVFX,
			Location,
			GetActorRotation(),
			bHasScaleParameter ? FVector::OneVector : FVector(Scale),
			true,
			false,
			ENCPoolMethod::AutoRelease);

		if (CollectVFXComp)
		{
			if (bHasScaleParameter)
			{
				CollectVFXComp->SetVariableFloat(FName("Scale"), Scale);
			}
			CollectVFXComp->Activate(true);
		}
	}

	if (CollectSFX)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CollectSFX, Location);
	}
}

void AMA_SoulPickup::RequestCollect()
{
	if (bCollectionRequested)
	{
		return;
	}

	bCollectionRequested = true;
	Collect();
}

void AMA_SoulPickup::DisablePickupInteraction()
{
	bAttracting = false;
	bBursting = false;
	bWaitingToAttract = false;
	SetActorTickEnabled(false);

	if (OverlapSphere)
	{
		OverlapSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMA_SoulPickup::OnSphereOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!Cast<AMA_CharacterBase>(OtherActor)) return;
	RequestCollect();
}
