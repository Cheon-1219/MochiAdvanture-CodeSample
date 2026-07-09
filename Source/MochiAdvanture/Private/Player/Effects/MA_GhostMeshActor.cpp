#include "Player/Effects/MA_GhostMeshActor.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AMA_GhostMeshActor::AMA_GhostMeshActor()
{
	PrimaryActorTick.bCanEverTick = true;

	GhostMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("GhostMesh"));
	SetRootComponent(GhostMesh);
	GhostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GhostMesh->SetCastShadow(false);
	GhostMesh->bReceivesDecals = false;
}

void AMA_GhostMeshActor::InitGhost(USkeletalMeshComponent* SourceMesh)
{
	if (!SourceMesh) return;

	ActiveInitialOpacity = InitialOpacity;
	ActiveFadeDuration   = FadeDuration;
	ActiveEasingExponent = FadeEasingExponent;

	SnapshotPose(SourceMesh);
	ApplyMaterial(GhostMaterial, InitialOpacity);
	bFading = true;
}

void AMA_GhostMeshActor::InitSuccessGhost(USkeletalMeshComponent* SourceMesh)
{
	if (!SourceMesh) return;

	ActiveInitialOpacity = SuccessInitialOpacity;
	ActiveFadeDuration   = SuccessFadeDuration;
	ActiveEasingExponent = SuccessFadeEasingExponent;

	SnapshotPose(SourceMesh);
	ApplyMaterial(SuccessMaterial, SuccessInitialOpacity);
	bFading = true;
}

void AMA_GhostMeshActor::InitStaticGhost(USkeletalMeshComponent* SourceMesh)
{
	if (!SourceMesh) return;

	ActiveInitialOpacity = SuccessInitialOpacity;
	SnapshotPose(SourceMesh);
	ApplyMaterial(SuccessMaterial ? SuccessMaterial : GhostMaterial, ActiveInitialOpacity);
	bFading = false;
}

void AMA_GhostMeshActor::InitTimedGhost(USkeletalMeshComponent* SourceMesh, UMaterialInterface* Material, float Opacity, float FadeInDuration, float HoldDuration, float FadeOutDuration, FVector MeshScale)
{
	if (!SourceMesh) return;

	ActiveInitialOpacity = Opacity;
	ActiveFadeInDuration = FadeInDuration;
	ActiveHoldDuration = HoldDuration;
	ActiveFadeDuration = FadeOutDuration;
	ActiveEasingExponent = SuccessFadeEasingExponent;
	Elapsed = 0.f;

	SnapshotPose(SourceMesh);
	GhostMesh->SetWorldScale3D(GhostMesh->GetComponentScale() * MeshScale);
	UMaterialInterface* ResolvedMaterial = Material;
	if (!ResolvedMaterial)
	{
		ResolvedMaterial = SuccessMaterial ? SuccessMaterial.Get() : GhostMaterial.Get();
	}
	ApplyMaterial(ResolvedMaterial, ActiveInitialOpacity);
	bFading = true;
}

void AMA_GhostMeshActor::SnapshotPose(USkeletalMeshComponent* SourceMesh)
{
	GhostMesh->SetSkinnedAssetAndUpdate(SourceMesh->GetSkinnedAsset());
	GhostMesh->SetWorldTransform(SourceMesh->GetComponentTransform());

	const int32 NumBones = SourceMesh->GetNumBones();
	for (int32 i = 0; i < NumBones; ++i)
	{
		GhostMesh->SetBoneTransformByName(
			SourceMesh->GetBoneName(i), SourceMesh->GetBoneTransform(i), EBoneSpaces::WorldSpace
		);
	}
}

void AMA_GhostMeshActor::ApplyMaterial(UMaterialInterface* Material, float InInitialOpacity)
{
	if (!Material) return;

	GhostMID = UMaterialInstanceDynamic::Create(Material, this);
	GhostMID->SetScalarParameterValue(TEXT("Opacity"), InInitialOpacity);

	const int32 Num = GhostMesh->GetNumMaterials();
	for (int32 i = 0; i < Num; ++i)
	{
		GhostMesh->SetMaterial(i, GhostMID);
	}
}

void AMA_GhostMeshActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bFading) return;

	Elapsed += DeltaTime;

	const float FadeInDuration = FMath::Max(ActiveFadeInDuration, 0.f);
	const float HoldDuration = FMath::Max(ActiveHoldDuration, 0.f);
	const float FadeOutDuration = FMath::Max(ActiveFadeDuration, 0.01f);
	const float FadeOutStartTime = FadeInDuration + HoldDuration;
	const float DestroyTime = FadeOutStartTime + FadeOutDuration;

	float OpacityAlpha = 1.f;
	if (FadeInDuration > 0.f && Elapsed < FadeInDuration)
	{
		OpacityAlpha = FMath::Clamp(Elapsed / FadeInDuration, 0.f, 1.f);
	}
	else if (Elapsed >= FadeOutStartTime)
	{
		const float LinearAlpha = FMath::Clamp((Elapsed - FadeOutStartTime) / FadeOutDuration, 0.f, 1.f);
		const float EasedAlpha  = FMath::Pow(LinearAlpha, ActiveEasingExponent);
		OpacityAlpha = 1.f - EasedAlpha;
	}

	if (GhostMID)
	{
		GhostMID->SetScalarParameterValue(TEXT("Opacity"), ActiveInitialOpacity * OpacityAlpha);
	}

	if (Elapsed >= DestroyTime)
	{
		Destroy();
	}
}
