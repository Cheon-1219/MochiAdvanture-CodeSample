// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Projectile/Straight/MA_StraightProjectile.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AMA_StraightProjectile::AMA_StraightProjectile()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

void AMA_StraightProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnOverlapBegin(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	
	if (!OtherActor)
	{
		return;
	}

	if (OtherActor == this || OtherActor == GetOwner() || OtherActor == GetInstigator())
	{
		return;
	}

	if (IsActorIgnored(OtherActor))
	{
		return;
	}

	if (!CanApplyDirectDamageTo(OtherActor))
	{
		return;
	}

	const bool bImplementsDamagable = OtherActor->Implements<UMA_DamagableInterface>();
	const float HitDamage = ComputeDamageWithDamageTypeScale(Damage);
	const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
		OtherActor,
		HitDamage,
		GetActorForwardVector(),
		SweepResult,
		GetInstigator() ? GetInstigator()->GetController() : nullptr,
		this,
		ResolveDamageTypeClass()
	);

	if (AppliedDamage <= 0.f)
	{
		return;
	}

	Pierce -= 1;

	if (bImplementsDamagable)
	{
		// 아이템 효과 실행 (체인 라이트닝 등) — 피격 시점 투사체 위치를 기준점으로 전달
		ApplyEffects(OtherActor, GetActorLocation());
	}

	if (Pierce <= 0)
	{
		TryDestroy();
	}
}

void AMA_StraightProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
	
	TryDestroy();
}

void AMA_StraightProjectile::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	Super::InitializeProjectile(InitParams);
	
	const float FinalSpeed = InitParams.ProjectileSpeed * SpeedMultiplier;
	if (ProjectileMovementComponent)
	{
		Damage = InitParams.Damage;
		ProjectileMovementComponent->InitialSpeed = FinalSpeed;
		ProjectileMovementComponent->MaxSpeed     = FinalSpeed;
		SourceProjectileSpeed = FinalSpeed;
		// BeginPlay 이후 호출 시에도 속도가 즉시 반영되도록 Velocity 직접 설정
		ProjectileMovementComponent->Velocity = GetActorForwardVector() * FinalSpeed;
	}

	MaxRange = InitParams.Range * RangeMultiplier;
	Pierce = InitParams.Pierce;
	StartLocation = GetActorLocation();
	CurrentScale = FVector(InitParams.Scale);
	StartRangeDestroyTimer(MaxRange, FinalSpeed);

	if (InitParams.Material)
	{
		StaticMeshComponent->SetMaterial(0, InitParams.Material);
	}
	StaticMeshComponent->SetRelativeScale3D(CurrentScale);
	SphereComponent->SetCollisionProfileName(CollisionProfileName);

	// 콜리전 활성화 — 이 시점에 이미 오버랩 중인 액터도 BeginOverlap을 받는다.
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

FVector AMA_StraightProjectile::GetSpawnEffectScale() const
{
	return CurrentScale * SpawnEffectScaleMultiplier;
}

FVector AMA_StraightProjectile::GetDestroyEffectScale() const
{
	return CurrentScale * DestroyEffectScaleMultiplier;
}

FVector AMA_StraightProjectile::GetHitEffectScale() const
{
	return CurrentScale * HitEffectScaleMultiplier;
}
