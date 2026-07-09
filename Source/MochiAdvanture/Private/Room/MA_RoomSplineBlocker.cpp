#include "Room/MA_RoomSplineBlocker.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "NavAreas/NavArea_Null.h"

namespace
{
	const FName GeneratedCollisionTag(TEXT("RoomSplineBlockerGenerated"));
}

AMA_RoomSplineBlocker::AMA_RoomSplineBlocker()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComp->SetMobility(EComponentMobility::Static);
	SetRootComponent(RootComp);

	SplineComp = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SplineComp->SetMobility(EComponentMobility::Static);
	SplineComp->SetupAttachment(RootComp);
	SplineComp->SetClosedLoop(bClosedLoop);
}

void AMA_RoomSplineBlocker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ClearGeneratedCollisionBoxes();
	BuildCollisionBoxes();
}

void AMA_RoomSplineBlocker::ClearGeneratedCollisionBoxes()
{
	TArray<UBoxComponent*> BoxComponents;
	GetComponents(BoxComponents);

	for (UBoxComponent* BoxComponent : BoxComponents)
	{
		if (BoxComponent && BoxComponent->ComponentHasTag(GeneratedCollisionTag))
		{
			BoxComponent->DestroyComponent();
		}
	}

	GeneratedCollisionBoxes.Empty();
}

void AMA_RoomSplineBlocker::BuildCollisionBoxes()
{
	if (!SplineComp || SplineComp->GetNumberOfSplinePoints() < 2)
	{
		return;
	}

	SplineComp->SetClosedLoop(bClosedLoop, true);

	const float SplineLength = SplineComp->GetSplineLength();
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float SafeMaxSegmentLength = FMath::Max(MaxSegmentLength, 10.f);
	const int32 SegmentCount = FMath::Max(1, FMath::CeilToInt(SplineLength / SafeMaxSegmentLength));
	const float SegmentDistance = SplineLength / SegmentCount;

	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const float StartDistance = SegmentDistance * SegmentIndex;
		const float EndDistance = (SegmentIndex == SegmentCount - 1)
			? SplineLength
			: SegmentDistance * (SegmentIndex + 1);

		const FVector StartLocation = SplineComp->GetLocationAtDistanceAlongSpline(StartDistance, ESplineCoordinateSpace::World);
		const FVector EndLocation = SplineComp->GetLocationAtDistanceAlongSpline(EndDistance, ESplineCoordinateSpace::World);
		const FVector SegmentVector = EndLocation - StartLocation;
		const float SegmentLength = SegmentVector.Size();
		if (SegmentLength <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		const float WallHalfHeight = FMath::Max(WallHeight * 0.5f, 0.5f);
		const FVector Center = (StartLocation + EndLocation) * 0.5f;
		const FRotator Rotation = SegmentVector.Rotation();
		const FVector Extent(
			SegmentLength * 0.5f + SegmentOverlap,
			FMath::Max(WallThickness * 0.5f, 0.5f),
			WallHalfHeight
		);

		CreateCollisionBox(SegmentIndex, Center, Rotation, Extent);
	}
}

UBoxComponent* AMA_RoomSplineBlocker::CreateCollisionBox(int32 SegmentIndex, const FVector& Center, const FRotator& Rotation, const FVector& Extent)
{
	const FName BaseComponentName(*FString::Printf(TEXT("WallSegment_%03d"), SegmentIndex));
	const FName ComponentName = MakeUniqueObjectName(this, UBoxComponent::StaticClass(), BaseComponentName);
	UBoxComponent* BoxComponent = NewObject<UBoxComponent>(this, ComponentName);
	if (!BoxComponent)
	{
		return nullptr;
	}

	BoxComponent->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	BoxComponent->ComponentTags.Add(GeneratedCollisionTag);
	BoxComponent->SetMobility(EComponentMobility::Static);
	BoxComponent->SetupAttachment(RootComp);
	BoxComponent->SetBoxExtent(Extent, false);
	BoxComponent->SetCollisionProfileName(CollisionProfileName);

	BoxComponent->bDynamicObstacle = bUseExplicitNavBlockArea;
	if (bUseExplicitNavBlockArea)
	{
		BoxComponent->SetAreaClassOverride(UNavArea_Null::StaticClass());
	}
	else
	{
		BoxComponent->SetAreaClassOverride(nullptr);
	}
	BoxComponent->SetCanEverAffectNavigation(bCanAffectNavigation);

	AddInstanceComponent(BoxComponent);
	BoxComponent->RegisterComponent();
	BoxComponent->SetWorldLocationAndRotation(Center, Rotation);

	GeneratedCollisionBoxes.Add(BoxComponent);
	return BoxComponent;
}
