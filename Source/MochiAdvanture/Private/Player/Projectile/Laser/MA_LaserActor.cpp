#include "Player/Projectile/Laser/MA_LaserActor.h"

#include "Components/SphereComponent.h"
#include "Interface/MA_DamagableInterface.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"


AMA_LaserActor::AMA_LaserActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMA_LaserActor::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	// Effects 배열만 초기화 (부모의 공통 처리)
	Super::InitializeProjectile(InitParams);

	Damage       = InitParams.Damage;
	MaxRange     = InitParams.Range * RangeMultiplier;
	Pierce       = InitParams.Pierce;
	CurrentScale = FVector(InitParams.Scale);
	SweepRadius  = BaseSweepRadius * InitParams.Scale;

	// 레이저는 트레이스 기반이므로 SphereComponent 콜리전 불필요
	if (SphereComponent)
	{
		SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// 물리 투사체 이동 비활성화
	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->SetActive(false);
	}

	// 메시 숨김 (레이저는 빔 VFX로만 표현)
	if (StaticMeshComponent)
	{
		StaticMeshComponent->SetVisibility(false);
		if (InitParams.Material)
		{
			StaticMeshComponent->SetMaterial(0, InitParams.Material);
		}
	}

	// 레이저 트레이스 수행 및 빔 끝점 계산
	const FVector LaserStart = GetActorLocation();
	const FVector Direction  = GetActorForwardVector();
	const FVector BeamEnd    = PerformLaserTrace(LaserStart, Direction, MaxRange, InitParams.Pierce);

	// Niagara 빔 시스템에 끝점·두께 전달 후 활성화
	if (NiagaraComponent)
	{
		NiagaraComponent->SetVectorParameter(BeamEndParamName, BeamEnd);
		NiagaraComponent->SetFloatParameter(BeamWidthParamName, InitParams.Scale);
		NiagaraComponent->Activate(true);
	}

#if !UE_BUILD_SHIPPING
	if (DebugDrawDuration > 0.f)
	{
		// Box 형태로 실제 데미지 판정 범위를 시각화 (판정 박스와 1:1 대응)
		const FVector BeamCenter    = (LaserStart + BeamEnd) * 0.5f;
		const float   BeamHalfLen   = FVector::Dist(LaserStart, BeamEnd) * 0.5f;
		const FVector HalfExtent    = FVector(BeamHalfLen, SweepRadius, SweepRadius);
		const FQuat   BoxDebugRot   = FRotationMatrix::MakeFromX(Direction).ToQuat();

		DrawDebugBox(
			GetWorld(),
			BeamCenter,
			HalfExtent,
			BoxDebugRot,
			FColor::Red,
			false,
			DebugDrawDuration
		);
	}
#endif

	// FlashDuration 이후 소멸
	GetWorldTimerManager().SetTimer(
		DestroyTimerHandle,
		this,
		&AMA_LaserActor::TryDestroy,
		FlashDuration,
		false
	);
}

FVector AMA_LaserActor::PerformLaserTrace(const FVector& InStartLocation, const FVector& Direction, float Range, int32 InPierce)
{
	const FVector TraceEnd = InStartLocation + Direction * Range;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	if (GetOwner())      QueryParams.AddIgnoredActor(GetOwner());
	if (GetInstigator()) QueryParams.AddIgnoredActor(GetInstigator());

	// 초기화된 투사체 프로파일 기준으로 Sweep한다.
	// PlayerProjectile은 EnemyCharacter를, EnemyProjectile은 PlayerCharacter를 감지한다.
	const FQuat           BoxRot   = FRotationMatrix::MakeFromX(Direction).ToQuat();
	const FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(1.f, SweepRadius, SweepRadius));

	TArray<FHitResult> AllHits;
	GetWorld()->SweepMultiByProfile(AllHits, InStartLocation, TraceEnd, BoxRot, CollisionProfileName, BoxShape, QueryParams);

	// SweepMultiByProfile 결과는 거리순 정렬 보장.
	// bBlockingHit=true → 벽(Block), false → 적(Overlap).
	int32   RemainingPierce = InPierce;
	float   CurrentDamage   = Damage;
	FVector BeamEnd         = TraceEnd;

	for (const FHitResult& Hit : AllHits)
	{
		// 벽 충돌 → 빔이 여기서 막힘
		if (Hit.bBlockingHit)
		{
			BeamEnd = Hit.ImpactPoint;
			break;
		}

		// 프로파일과 투사체 타입 기준으로 데미지 대상인지 확인
		AActor* HitActor = Hit.GetActor();
		if (!CanApplyDirectDamageTo(HitActor)) continue;

		Damage = CurrentDamage;
		const float DamageToApply = ComputeDamageWithDamageTypeScale(CurrentDamage);
		UGameplayStatics::ApplyPointDamage(
			HitActor,
			DamageToApply,
			Direction,
			Hit,
			GetInstigator() ? GetInstigator()->GetController() : nullptr,
			this,
			ResolveDamageTypeClass()
		);

		if (HitActor->Implements<UMA_DamagableInterface>())
		{
			ApplyEffects(HitActor, Hit.ImpactPoint);
		}

		--RemainingPierce;
		if (RemainingPierce <= 0)
		{
			BeamEnd = Hit.ImpactPoint;
			break;
		}
	}

	Damage = CurrentDamage;
	return BeamEnd;
}

void AMA_LaserActor::TryDestroy()
{
	// 빔 액터는 별도 소멸 VFX 없이 즉시 제거
	// (Niagara 빔 컴포넌트가 액터와 함께 사라짐)
	Destroy();
}

void AMA_LaserActor::HandleRoomTransitionCleanup_Implementation()
{
	// 룸 전환 시 타이머 취소 후 즉시 제거
	GetWorldTimerManager().ClearTimer(DestroyTimerHandle);
	TryDestroy();
}

void AMA_LaserActor::HandleRoomClearCleanup_Implementation()
{
	// 룸 클리어 시에도 빔 VFX는 TryDestroy 흐름으로 자연스럽게 정리한다.
	GetWorldTimerManager().ClearTimer(DestroyTimerHandle);
	TryDestroy();
}
