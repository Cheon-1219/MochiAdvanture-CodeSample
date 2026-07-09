// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/Projectile/SkyLaser/MA_SkyLaserProjectile.h"

#include "AI/MA_TelegraphActor.h"
#include "Interface/MA_DamagableInterface.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utility/MA_CollisionChannels.h"

AMA_SkyLaserProjectile::AMA_SkyLaserProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	// 이동 없음
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
	ProjectileMovementComponent->InitialSpeed           = 0.f;
	ProjectileMovementComponent->Velocity               = FVector::ZeroVector;
	ProjectileMovementComponent->Deactivate();
}

void AMA_SkyLaserProjectile::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	Super::InitializeProjectile(InitParams);

	Damage = InitParams.Damage;
	Scale  = InitParams.Scale * 2.f;
	CurrentScale = FVector(Scale / 2.f);

	if (InitParams.Material)
	{
		StaticMeshComponent->SetMaterial(0, InitParams.Material);
	}
	StaticMeshComponent->SetRelativeScale3D(CurrentScale);

	// 타겟 위치를 바닥 기준으로 정밀 계산 (Arc와 동일한 방식)
	const FVector RawTarget = InitParams.TargetLocation;
	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(GetOwner());

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		RawTarget + FVector(0.f, 0.f, 1000.f),
		RawTarget - FVector(0.f, 0.f, 3000.f),
		ECC_Visibility,
		QueryParams
	);
	TargetLocation = bHit ? HitResult.ImpactPoint : RawTarget;

	// 타겟 위치로 텔레포트
	SetActorLocation(TargetLocation);

	// 예고 데칼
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

	// ProjectileSpeed에 비례한 딜레이 계산 (Arc의 FlightTime과 동일한 커브)
	const float NormalizedSpeed = FMath::GetRangePct(100.f, 5000.f, InitParams.ProjectileSpeed);
	const float ClampedSpeed    = FMath::Clamp(NormalizedSpeed, 0.f, 1.f);
	const float CurvedAlpha     = FMath::InterpEaseOut(0.f, 1.f, ClampedSpeed, 2.f);
	const float DelayTime       = FMath::Lerp(DelayTimeAtMinSpeed, DelayTimeAtMaxSpeed, CurvedAlpha);

	if (IsValid(TelegraphActor))
	{
		TelegraphActor->StartFillProgress(DelayTime);
	}

	GetWorldTimerManager().SetTimer(StrikeTimerHandle, this, &AMA_SkyLaserProjectile::OnStrike, DelayTime, false);

	// 콜리전 비활성 유지 (데미지는 OnStrike에서 직접 처리)
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMA_SkyLaserProjectile::OnStrike()
{
	TArray<AActor*> LocalIgnoredActors;
	LocalIgnoredActors.Add(this);
	if (GetOwner())      LocalIgnoredActors.Add(GetOwner());
	if (GetInstigator()) LocalIgnoredActors.AddUnique(GetInstigator());

	const float DamageRadius = TelegraphBaseSize * Scale;
	ApplyRadialDamageByTargetPolicy(TargetLocation, DamageRadius, Damage, LocalIgnoredActors, DamageTypeClass);

	// 반경 내 AI에 아이템 효과 실행
	if (!ShouldApplyProjectileEffects())
	{
		UGameplayStatics::PlayWorldCameraShake(
			GetWorld(),
			CameraShakeClass,
			TargetLocation,
			ShakeInnerRadius,
			ShakeOuterRadius,
			1.f,
			false
		);

		TryDestroy();
		return;
	}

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
		ApplyEffects(HitActor, TargetLocation);
	}

	UGameplayStatics::PlayWorldCameraShake(
		GetWorld(),
		CameraShakeClass,
		TargetLocation,
		ShakeInnerRadius,
		ShakeOuterRadius,
		1.f,
		false
	);

	TryDestroy();
}

void AMA_SkyLaserProjectile::TryDestroy()
{
	if (bDestroyStarted)
	{
		return;
	}
	bDestroyStarted = true;

	GetWorldTimerManager().ClearTimer(StrikeTimerHandle);

	if (IsValid(TelegraphActor))
	{
		TelegraphActor->DestroyTelegraph();
		TelegraphActor = nullptr;
	}

	// Super::TryDestroy()가 DestroyEffects(Niagara)를 GetActorLocation() = TargetLocation에 스폰
	Super::TryDestroy();
}
