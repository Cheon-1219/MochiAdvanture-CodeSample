#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_EnemySpawnArea.generated.h"

class USceneComponent;
class USplineComponent;

/**
 * 방에 배치하는 스플라인 기반 적 스폰 영역.
 * Closed Loop 스플라인 내부에서 랜덤 위치를 뽑고 NavMesh/플레이어 거리/충돌 조건을 통과한 Transform을 반환한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_EnemySpawnArea : public AActor
{
	GENERATED_BODY()

public:
	AMA_EnemySpawnArea();

	/**
	 * 스폰 가능한 랜덤 Transform을 찾는다.
	 * 실패 시 false를 반환하며 OutTransform은 변경하지 않는다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Room|Combat")
	bool GetRandomSpawnTransform(
		FTransform& OutTransform,
		const AActor* AvoidActor = nullptr,
		float MinDistanceFromAvoidActor = 0.f,
		float MaxDistanceFromAvoidActor = 0.f) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Room|Combat")
	USplineComponent* GetSpawnSpline() const { return SpawnSpline; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room|Combat")
	TObjectPtr<USceneComponent> RootComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room|Combat", meta = (ToolTip = "Closed Loop로 설정해 적 스폰 가능 영역의 외곽선을 그립니다."))
	TObjectPtr<USplineComponent> SpawnSpline;

	/** 스플라인 내부 랜덤 후보를 찾는 최대 시도 횟수. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Spawn", meta = (ClampMin = "1"))
	int32 MaxSpawnAttempts = 32;

	/** 스플라인을 폴리곤으로 변환할 때 사용할 샘플 간격(cm). 작을수록 곡선을 더 정확하게 따른다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Spawn", meta = (ClampMin = "10.0", Units = "cm"))
	float SplineSampleSpacing = 100.f;

	/** true이면 후보 위치를 NavMesh 위로 보정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Navigation")
	bool bProjectToNavigation = true;

	/** NavMesh projection 탐색 Extent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Navigation", meta = (EditCondition = "bProjectToNavigation"))
	FVector NavigationProjectExtent = FVector(200.f, 200.f, 500.f);

	/** true이면 최종 위치에 스폰 캡슐이 겹치는 blocking collision이 있는지 검사한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Collision")
	bool bCheckSpawnCollision = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Collision", meta = (ClampMin = "1.0", EditCondition = "bCheckSpawnCollision", Units = "cm"))
	float SpawnCollisionRadius = 42.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Collision", meta = (ClampMin = "1.0", EditCondition = "bCheckSpawnCollision", Units = "cm"))
	float SpawnCollisionHalfHeight = 96.f;

	/** NavMesh/스플라인 바닥 위치에서 실제 SpawnActor 위치까지 올릴 Z 오프셋. Character 캡슐 중심 기준으로 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Collision", meta = (Units = "cm"))
	float SpawnLocationZOffset = 96.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Collision", meta = (EditCondition = "bCheckSpawnCollision"))
	TEnumAsByte<ECollisionChannel> SpawnCollisionChannel = ECC_Pawn;

	/** true이면 AvoidActor가 유효할 때 스폰 회전을 AvoidActor 쪽으로 맞춘다. false이면 SpawnArea 액터 회전을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Combat|Spawn")
	bool bFaceAvoidActorOnSpawn = true;

private:
	bool BuildSplinePolygon(TArray<FVector2D>& OutPolygon, FBox2D& OutBounds) const;
	bool IsPointInsidePolygon(const FVector2D& Point, const TArray<FVector2D>& Polygon) const;
	bool PassesAvoidance(
		const FVector& CandidateLocation,
		const AActor* AvoidActor,
		float MinDistanceFromAvoidActor,
		float MaxDistanceFromAvoidActor) const;
	bool PassesCollisionCheck(const FVector& CandidateLocation) const;
	FRotator GetSpawnRotation(const FVector& SpawnLocation, const AActor* AvoidActor) const;
};
