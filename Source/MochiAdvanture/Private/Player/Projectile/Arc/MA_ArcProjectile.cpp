#include "Player/Projectile/Arc/MA_ArcProjectile.h"

#include "AI/MA_TelegraphActor.h"
#include "Interface/MA_DamagableInterface.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utility/MA_CollisionChannels.h"

AMA_ArcProjectile::AMA_ArcProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	
	ProjectileMovementComponent->ProjectileGravityScale = 0.5f;
	ProjectileMovementComponent->bInitialVelocityInLocalSpace = false;
	ProjectileMovementComponent->InitialSpeed = 0.f;
	ProjectileMovementComponent->Velocity = FVector::ZeroVector;
	
	
}

void AMA_ArcProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnOverlapBegin(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
}

void AMA_ArcProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);

	bHitted = true;
	TryDestroy();
}

void AMA_ArcProjectile::TryDestroy()
{
	if (bDestroyStarted)
	{
		return;
	}

	bDestroyStarted = true;

	if (!bHitted)
	{
		ApplyImpactEffect();
	}

	if (IsValid(TelegraphActor))
	{
		TelegraphActor->DestroyTelegraph();
		TelegraphActor = nullptr;
	}
	
	UGameplayStatics::PlayWorldCameraShake(
		GetWorld(),
		CameraShakeClass,
		GetActorLocation(),
		ShakeInnerRadius,
		ShakeOuterRadius,
		1.f,
		false);

	Super::TryDestroy();
}

void AMA_ArcProjectile::ApplyImpactEffect()
{
	TArray<AActor*> LocalIgnoredActors;
	LocalIgnoredActors.Add(this);

	if (AActor* OwnerActor = GetOwner())
	{
		LocalIgnoredActors.Add(OwnerActor);
	}

	if (APawn* InstigatorPawn = GetInstigator())
	{
		LocalIgnoredActors.AddUnique(InstigatorPawn);
	}

	const float DamageRadius = TelegraphBaseSize * Scale;
	ApplyRadialDamageByTargetPolicy(TargetLocation, DamageRadius, Damage, LocalIgnoredActors, DamageTypeClass);

	// 폭발 반경 내 AI에 아이템 효과 실행 (체인 라이트닝 등)
	if (!ShouldApplyProjectileEffects())
	{
		return;
	}

	{
		TArray<AActor*> HitActors;
		TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
		ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));
		ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::DamageableObject));

		UKismetSystemLibrary::SphereOverlapActors(
			GetWorld(),
			TargetLocation,
			DamageRadius,
			ObjectTypes,
			nullptr,
			LocalIgnoredActors,
			HitActors
		);

		for (AActor* HitActor : HitActors)
		{
			if (!HitActor || !HitActor->Implements<UMA_DamagableInterface>()) continue;
			if (!IMA_DamagableInterface::Execute_IsAlive(HitActor)) continue;
			ApplyEffects(HitActor, HitActor->GetActorLocation());
		}
	}

	// UKismetSystemLibrary::DrawDebugSphere(
	// 	GetWorld(),
	// 	TargetLocation,
	// 	DamageRadius,
	// 	16,
	// 	FLinearColor::Red,
	// 	1.f,
	// 	2.f
	// );
}

void AMA_ArcProjectile::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	Super::InitializeProjectile(InitParams);
	SetActorTickEnabled(true);
	
	StartLocation = GetActorLocation();
	Damage = InitParams.Damage;
	Scale = InitParams.Scale;
	
	if (InitParams.Material)
	{
		StaticMeshComponent->SetMaterial(0, InitParams.Material);
	}
	StaticMeshComponent->SetRelativeScale3D(FVector(Scale));

	SphereComponent->SetCollisionProfileName(CollisionProfileName);

	if (!ProjectileMovementComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjectileMovementComponent is NULL. NAME : %s"), *GetName());
		return;
	}

	FVector Forward = GetActorForwardVector();
	Forward.Z = 0.f;
	Forward = Forward.GetSafeNormal();

	const FVector RawTargetLocation = InitParams.TargetLocation;

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(GetOwner());

	const FVector TraceStart = RawTargetLocation + FVector(0.f, 0.f, 1000.f);
	const FVector TraceEnd = RawTargetLocation - FVector(0.f, 0.f, 3000.f);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

	TargetLocation = bHit ? HitResult.ImpactPoint : RawTargetLocation;

	if (TelegraphActorClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TelegraphActor = GetWorld()->SpawnActor<AMA_TelegraphActor>(
			TelegraphActorClass,
			TargetLocation,
			FRotator(-90.f, 0.f, 0.f),
			SpawnParams
		);
		if (IsValid(TelegraphActor))
		{
			const float TelegraphSize = TelegraphBaseSize * Scale;
			TelegraphActor->InitializeTelegraph(TelegraphMaterial, FVector2D(TelegraphSize, TelegraphSize));
		}
	}

	const float NormalizedSpeed = FMath::GetRangePct(100.f, 5000.f, InitParams.ProjectileSpeed);
	const float ClampedSpeed = FMath::Clamp(NormalizedSpeed, 0.f, 1.f);
	const float CurvedAlpha = FMath::InterpEaseOut(0.f, 1.f, ClampedSpeed, 2.f);
	const float FlightTime = FMath::Lerp(FlightTimeAtMinSpeed, FlightTimeAtMaxSpeed, CurvedAlpha);

	if (IsValid(TelegraphActor))
	{
		TelegraphActor->StartFillProgress(FlightTime);
	}

	const float GravityZ = GetWorld()->GetGravityZ() * ProjectileMovementComponent->ProjectileGravityScale;
	const FVector Delta = TargetLocation - StartLocation;
	const FVector GravityVector = FVector(0.f, 0.f, GravityZ);
	const FVector LaunchVelocity = Delta / FlightTime - 0.5f * GravityVector * FlightTime;

	ProjectileMovementComponent->StopMovementImmediately();
	ProjectileMovementComponent->Velocity = LaunchVelocity;
	ProjectileMovementComponent->Activate();
	ProjectileMovementComponent->bRotationFollowsVelocity = true;

	// 콜리전 활성화 — 이 시점에 이미 오버랩 중인 액터도 BeginOverlap을 받는다.
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AMA_ArcProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDestroyStarted)
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();

	const float Dist2D = FVector::Dist2D(CurrentLocation, TargetLocation);
	const bool bCloseEnoughXY = Dist2D <= ArriveAcceptanceRadius;
	const bool bLowEnoughZ = CurrentLocation.Z <= TargetLocation.Z + 50.f;

	if (bCloseEnoughXY && bLowEnoughZ)
	{
		TryDestroy();
	}
}
