// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_TelegraphActor.generated.h"

UCLASS()
class MOCHIADVANTURE_API AMA_TelegraphActor : public AActor
{
	GENERATED_BODY()

public:
	AMA_TelegraphActor();

	virtual void Tick(float DeltaTime) override;

	void InitializeTelegraph(UMaterialInterface* InMaterial, const FVector2D& InHalfExtent, float InHeightOffset = 5.f);
	void UpdateTelegraph(const FVector& InLocation, const FRotator& InRotation, const FVector2D& InHalfExtent);
	void StartFillProgress(float InDuration);

	void DestroyTelegraph();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootComp;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> DecalComp;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Spawn")
	float DecalThickness = 256.f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Spawn")
	float FadeDuration = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Spawn")
	float FadeMaxOpacity = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Progress")
	FName OpacityParameterName = TEXT("Opacity");

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Progress")
	FName FillProgressParameterName = TEXT("FillProgress");

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Progress")
	FName WarningPulseParameterName = TEXT("WarningPulse");

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WarningStartProgress = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Progress", meta = (ClampMin = "0.0"))
	float WarningPulseFrequency = 12.f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Destroy")
	float DestroyFadeDuration = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Telegraph|Destroy")
	float DestroyExpandScale = 1.5f;

private:
	float FadeElapsed = 0.f;
	float FillElapsed = 0.f;
	float FillDuration = 0.f;
	bool bUseFillProgress = false;

	bool bIsDestroying = false;
	float DestroyFadeElapsed = 0.f;
	FVector BaseDecalSize = FVector::ZeroVector;
};
