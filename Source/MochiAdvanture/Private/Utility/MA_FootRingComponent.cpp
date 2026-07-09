#include "Utility/MA_FootRingComponent.h"

#include "Components/CapsuleComponent.h"

UMA_FootRingComponent::UMA_FootRingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	SetUsingAbsoluteScale(true);

	DecalSize = FVector(64.f, 60.f, 60.f);
	SortOrder = RingSortOrder;
	FadeScreenSize = 0.001f;
}

void UMA_FootRingComponent::OnRegister()
{
	Super::OnRegister();

	RefreshFromOwnerCapsule();
}

void UMA_FootRingComponent::BeginPlay()
{
	Super::BeginPlay();

	RefreshFromOwnerCapsule();
}

void UMA_FootRingComponent::RefreshFromOwnerCapsule()
{
	SetSortOrder(RingSortOrder);

	const AActor* Owner = GetOwner();
	const UCapsuleComponent* Capsule = Owner ? Owner->FindComponentByClass<UCapsuleComponent>() : nullptr;
	if (Capsule && bAutoSizeFromCapsule)
	{
		const float CapsuleRadius = Capsule->GetScaledCapsuleRadius();
		const float CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		const float RingRadius = FMath::Clamp(CapsuleRadius * RingRadiusMultiplier, MinRingRadius, MaxRingRadius);

		DecalSize = FVector(ProjectionDepth, RingRadius, RingRadius);
		SetRelativeLocation(FVector(0.f, 0.f, -CapsuleHalfHeight + FootHeightOffset));
	}
	else
	{
		DecalSize.X = ProjectionDepth;
	}

	ApplyMaterialAndVisibility();
}

void UMA_FootRingComponent::SetRingVisible(bool bInVisible)
{
	SetVisibility(bInVisible, true);
}

void UMA_FootRingComponent::ApplyMaterialAndVisibility()
{
	if (RingMaterial)
	{
		SetDecalMaterial(RingMaterial);
	}

	SetVisibility(bStartVisible && GetDecalMaterial() != nullptr, true);
}
