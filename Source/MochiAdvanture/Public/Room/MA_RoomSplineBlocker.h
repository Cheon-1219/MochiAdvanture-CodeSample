#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_RoomSplineBlocker.generated.h"

class UBoxComponent;
class USceneComponent;
class USplineComponent;

/**
 * Level-placed spline wall that generates thin blocking boxes along a spline.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomSplineBlocker : public AActor
{
	GENERATED_BODY()

public:
	AMA_RoomSplineBlocker();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker")
	TObjectPtr<USceneComponent> RootComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker")
	TObjectPtr<USplineComponent> SplineComp;

	/** Collision profile applied to each generated wall segment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Collision")
	FName CollisionProfileName = TEXT("IgnoreEnemyWall");

	/** Wall thickness on the local Y axis of each generated box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Shape", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float WallThickness = 50.f;

	/** Full height of each generated box. The spline is treated as the center line of the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Shape", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float WallHeight = 300.f;

	/** Maximum length of one generated segment. Lower values follow curved splines more closely. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Shape", meta = (ClampMin = "10.0", UIMin = "10.0"))
	float MaxSegmentLength = 150.f;

	/** Extra length added to both ends of each segment to avoid tiny gaps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Shape", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float SegmentOverlap = 5.f;

	/** When true, connects the final spline point back to the first point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Shape")
	bool bClosedLoop = false;

	/** Allows generated collision boxes to contribute to navmesh generation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Navigation")
	bool bCanAffectNavigation = true;

	/** Uses NavArea_Null on generated boxes. Leave off for narrow passages unless AI leaks through. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Spline Blocker|Navigation")
	bool bUseExplicitNavBlockArea = false;

private:
	void ClearGeneratedCollisionBoxes();
	void BuildCollisionBoxes();
	UBoxComponent* CreateCollisionBox(int32 SegmentIndex, const FVector& Center, const FRotator& Rotation, const FVector& Extent);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> GeneratedCollisionBoxes;
};
