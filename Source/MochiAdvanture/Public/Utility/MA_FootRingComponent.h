#pragma once

#include "CoreMinimal.h"
#include "Components/DecalComponent.h"
#include "MA_FootRingComponent.generated.h"

class UCapsuleComponent;

UCLASS(ClassGroup=(Visual), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_FootRingComponent : public UDecalComponent
{
	GENERATED_BODY()

public:
	UMA_FootRingComponent();

	virtual void OnRegister() override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Foot Ring")
	void RefreshFromOwnerCapsule();

	UFUNCTION(BlueprintCallable, Category = "Foot Ring")
	void SetRingVisible(bool bInVisible);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring")
	TObjectPtr<UMaterialInterface> RingMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring", meta = (ClampMin = "0.0"))
	float RingRadiusMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring", meta = (ClampMin = "0.0"))
	float MinRingRadius = 36.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring", meta = (ClampMin = "0.0"))
	float MaxRingRadius = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring", meta = (ClampMin = "1.0"))
	float ProjectionDepth = 64.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring")
	float FootHeightOffset = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring")
	int32 RingSortOrder = -20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring")
	bool bAutoSizeFromCapsule = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot Ring")
	bool bStartVisible = true;

private:
	void ApplyMaterialAndVisibility();
};
