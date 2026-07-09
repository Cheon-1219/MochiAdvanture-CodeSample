#include "AI/Projectile/MA_AIHomingProjectile.h"

#include "AI/MA_AICharacterBase.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AMA_AIHomingProjectile::AMA_AIHomingProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	InitialLifeSpan = 30.f;
	ProjectileMovementComponent->bConstrainToPlane = true;
	ProjectileMovementComponent->SetPlaneConstraintAxisSetting(EPlaneConstraintAxisSetting::Z);
}

void AMA_AIHomingProjectile::BeginPlay()
{
	Super::BeginPlay();

	ProjectileMovementComponent->SetPlaneConstraintOrigin(GetActorLocation());

	AMA_AICharacterBase* AIOwner = Cast<AMA_AICharacterBase>(GetInstigator());
	if (!AIOwner)
	{
		return;
	}

	APawn* Target = AIOwner->GetTargetActor();
	if (!Target)
	{
		return;
	}

	ProjectileMovementComponent->bIsHomingProjectile = true;
	ProjectileMovementComponent->HomingTargetComponent = Target->GetRootComponent();
	ProjectileMovementComponent->HomingAccelerationMagnitude = HomingAccelerationMagnitude;
}

void AMA_AIHomingProjectile::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	Super::InitializeProjectile(InitParams);

	Damage = InitParams.Damage;
	const float FinalSpeed = InitParams.ProjectileSpeed;
	ProjectileMovementComponent->InitialSpeed = FinalSpeed;
	ProjectileMovementComponent->MaxSpeed     = FinalSpeed;
	ProjectileMovementComponent->Velocity     = GetActorForwardVector() * FinalSpeed;

	MaxRange = InitParams.Range;
	Pierce = InitParams.Pierce;
	StartLocation = GetActorLocation();
	CurrentScale = FVector(InitParams.Scale);
	StartRangeDestroyTimer(MaxRange, FinalSpeed);
	SetActorScale3D(CurrentScale);

	if (InitParams.Material)
	{
		StaticMeshComponent->SetMaterial(0, InitParams.Material);
	}
	SphereComponent->SetCollisionProfileName(InitParams.CollisionProfileName);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AMA_AIHomingProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnOverlapBegin(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	if (!OtherActor || OtherActor == this || OtherActor == GetOwner() || OtherActor == GetInstigator())
	{
		return;
	}

	if (!CanApplyDirectDamageTo(OtherActor))
	{
		return;
	}

	const float AppliedDamage = UGameplayStatics::ApplyPointDamage(OtherActor, Damage, GetActorForwardVector(), SweepResult,
		GetInstigator() ? GetInstigator()->GetController() : nullptr, this, UDamageType::StaticClass());

	if (AppliedDamage <= 0.f)
	{
		return;
	}

	const FVector HitLocation = SweepResult.ImpactPoint.IsNearlyZero() ? GetActorLocation() : FVector(SweepResult.ImpactPoint);
	PlayHitSFXAtLocation(HitLocation);

	Pierce -= 1;
	if (Pierce <= 0)
	{
		TryDestroy();
	}
}

void AMA_AIHomingProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
	TryDestroy();
}
