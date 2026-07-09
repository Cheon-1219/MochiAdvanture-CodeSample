#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_GhostMeshActor.generated.h"

class UPoseableMeshComponent;

/**
 * 회피 시 캐릭터 포즈를 스냅샷으로 찍어 반투명하게 페이드아웃 후 자동 소멸하는 Ghost 잔상 액터.
 * - InitGhost()        : 구르기 트레일용 (Trail 변수 사용)
 * - InitSuccessGhost() : 회피 성공용    (Success 변수 사용)
 */
UCLASS()
class MOCHIADVANTURE_API AMA_GhostMeshActor : public AActor
{
	GENERATED_BODY()

public:
	AMA_GhostMeshActor();

	virtual void Tick(float DeltaTime) override;

	/** 구르기 트레일용. 현재 포즈 스냅샷 고정 후 Trail 변수로 페이드아웃. */
	void InitGhost(USkeletalMeshComponent* SourceMesh);

	/** 회피 성공용. 현재 포즈 스냅샷 고정 후 Success 변수로 페이드아웃. */
	void InitSuccessGhost(USkeletalMeshComponent* SourceMesh);

	void InitStaticGhost(USkeletalMeshComponent* SourceMesh);

	void InitTimedGhost(USkeletalMeshComponent* SourceMesh, UMaterialInterface* Material, float Opacity, float FadeInDuration, float HoldDuration, float FadeOutDuration, FVector MeshScale);

	// ── 구르기 트레일 설정 ────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Trail")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Trail")
	float InitialOpacity = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Trail")
	float FadeDuration = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Trail")
	float FadeEasingExponent = 1.f;

	// ── 회피 성공 설정 ────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Success")
	TObjectPtr<UMaterialInterface> SuccessMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Success")
	float SuccessInitialOpacity = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Success")
	float SuccessFadeDuration = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ghost|Success")
	float SuccessFadeEasingExponent = 1.f;

private:
	void SnapshotPose(USkeletalMeshComponent* SourceMesh);
	void ApplyMaterial(UMaterialInterface* Material, float InInitialOpacity);

	UPROPERTY()
	TObjectPtr<UPoseableMeshComponent> GhostMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GhostMID;

	float ActiveInitialOpacity  = 1.f;
	float ActiveFadeInDuration  = 0.f;
	float ActiveHoldDuration    = 0.f;
	float ActiveFadeDuration    = 0.4f;
	float ActiveEasingExponent  = 1.f;

	float Elapsed  = 0.f;
	bool  bFading  = false;
};
