#include "Room/MA_EnemySpawnArea.h"

#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"

AMA_EnemySpawnArea::AMA_EnemySpawnArea()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootComp);

	SpawnSpline = CreateDefaultSubobject<USplineComponent>(TEXT("SpawnSpline"));
	SpawnSpline->SetupAttachment(RootComp);
	SpawnSpline->SetClosedLoop(true);
}

bool AMA_EnemySpawnArea::GetRandomSpawnTransform(
	FTransform& OutTransform,
	const AActor* AvoidActor,
	float MinDistanceFromAvoidActor,
	float MaxDistanceFromAvoidActor) const
{
	TArray<FVector2D> Polygon;
	FBox2D Bounds(ForceInit);
	if (!BuildSplinePolygon(Polygon, Bounds))
	{
		UE_LOG(LogTemp, Warning, TEXT("[EnemySpawnArea] %s: 유효한 Closed Loop 스폰 스플라인이 없습니다."), *GetName());
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	UNavigationSystemV1* NavSystem = bProjectToNavigation
		? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)
		: nullptr;

	for (int32 Attempt = 0; Attempt < MaxSpawnAttempts; ++Attempt)
	{
		const FVector2D Candidate2D(
			FMath::FRandRange(Bounds.Min.X, Bounds.Max.X),
			FMath::FRandRange(Bounds.Min.Y, Bounds.Max.Y));

		if (!IsPointInsidePolygon(Candidate2D, Polygon))
		{
			continue;
		}

		FVector CandidateLocation(Candidate2D.X, Candidate2D.Y, GetActorLocation().Z);
		if (NavSystem)
		{
			FNavLocation ProjectedLocation;
			if (!NavSystem->ProjectPointToNavigation(CandidateLocation, ProjectedLocation, NavigationProjectExtent))
			{
				continue;
			}
			CandidateLocation = ProjectedLocation.Location;
		}
		CandidateLocation.Z += SpawnLocationZOffset;

		if (!PassesAvoidance(CandidateLocation, AvoidActor, MinDistanceFromAvoidActor, MaxDistanceFromAvoidActor))
		{
			continue;
		}

		if (!PassesCollisionCheck(CandidateLocation))
		{
			continue;
		}

		OutTransform = FTransform(GetSpawnRotation(CandidateLocation, AvoidActor), CandidateLocation, FVector::OneVector);
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("[EnemySpawnArea] %s: %d회 시도했지만 유효한 적 스폰 위치를 찾지 못했습니다."),
		*GetName(), MaxSpawnAttempts);
	return false;
}

bool AMA_EnemySpawnArea::BuildSplinePolygon(TArray<FVector2D>& OutPolygon, FBox2D& OutBounds) const
{
	OutPolygon.Reset();
	OutBounds.Init();

	if (!IsValid(SpawnSpline) || SpawnSpline->GetNumberOfSplinePoints() < 3)
	{
		return false;
	}

	if (!SpawnSpline->IsClosedLoop())
	{
		return false;
	}

	const float SplineLength = SpawnSpline->GetSplineLength();
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const int32 SampleCount = FMath::Max(3, FMath::CeilToInt(SplineLength / FMath::Max(10.f, SplineSampleSpacing)));
	OutPolygon.Reserve(SampleCount);

	for (int32 Index = 0; Index < SampleCount; ++Index)
	{
		const float Distance = SplineLength * static_cast<float>(Index) / static_cast<float>(SampleCount);
		const FVector Location = SpawnSpline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
		const FVector2D Point(Location.X, Location.Y);

		if (!OutPolygon.IsEmpty() && FVector2D::Distance(OutPolygon.Last(), Point) <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		OutPolygon.Add(Point);
		OutBounds += Point;
	}

	return OutPolygon.Num() >= 3 && OutBounds.bIsValid;
}

bool AMA_EnemySpawnArea::IsPointInsidePolygon(const FVector2D& Point, const TArray<FVector2D>& Polygon) const
{
	bool bInside = false;
	int32 PreviousIndex = Polygon.Num() - 1;

	for (int32 CurrentIndex = 0; CurrentIndex < Polygon.Num(); ++CurrentIndex)
	{
		const FVector2D& Current = Polygon[CurrentIndex];
		const FVector2D& Previous = Polygon[PreviousIndex];

		const bool bCrossesY = (Current.Y > Point.Y) != (Previous.Y > Point.Y);
		if (bCrossesY)
		{
			const float IntersectX = (Previous.X - Current.X) * (Point.Y - Current.Y)
				/ (Previous.Y - Current.Y + SMALL_NUMBER) + Current.X;
			if (Point.X < IntersectX)
			{
				bInside = !bInside;
			}
		}

		PreviousIndex = CurrentIndex;
	}

	return bInside;
}

bool AMA_EnemySpawnArea::PassesAvoidance(
	const FVector& CandidateLocation,
	const AActor* AvoidActor,
	float MinDistanceFromAvoidActor,
	float MaxDistanceFromAvoidActor) const
{
	if (!IsValid(AvoidActor))
	{
		return true;
	}

	const FVector AvoidLocation = AvoidActor->GetActorLocation();
	const FVector2D CandidateXY(CandidateLocation.X, CandidateLocation.Y);
	const FVector2D AvoidXY(AvoidLocation.X, AvoidLocation.Y);
	const float Distance = FVector2D::Distance(CandidateXY, AvoidXY);
	if (MinDistanceFromAvoidActor > 0.f && Distance < MinDistanceFromAvoidActor)
	{
		return false;
	}

	if (MaxDistanceFromAvoidActor > 0.f && Distance > MaxDistanceFromAvoidActor)
	{
		return false;
	}

	return true;
}

bool AMA_EnemySpawnArea::PassesCollisionCheck(const FVector& CandidateLocation) const
{
	if (!bCheckSpawnCollision)
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(
		FMath::Max(1.f, SpawnCollisionRadius),
		FMath::Max(1.f, SpawnCollisionHalfHeight));

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemySpawnAreaOverlap), false, this);
	return !World->OverlapBlockingTestByChannel(
		CandidateLocation,
		FQuat::Identity,
		SpawnCollisionChannel,
		Capsule,
		QueryParams);
}

FRotator AMA_EnemySpawnArea::GetSpawnRotation(const FVector& SpawnLocation, const AActor* AvoidActor) const
{
	if (bFaceAvoidActorOnSpawn && IsValid(AvoidActor))
	{
		FVector Direction = AvoidActor->GetActorLocation() - SpawnLocation;
		Direction.Z = 0.f;
		if (!Direction.IsNearlyZero())
		{
			return Direction.Rotation();
		}
	}

	return GetActorRotation();
}
