// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/MA_TelegraphActor.h"

#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"


AMA_TelegraphActor::AMA_TelegraphActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComp = CreateDefaultSubobject<USceneComponent>("RootComponent");
	SetRootComponent(RootComp);

	DecalComp = CreateDefaultSubobject<UDecalComponent>("DecalComponent");
	DecalComp->SetupAttachment(RootComp);

	SetActorEnableCollision(false);
}

void AMA_TelegraphActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!DynamicMaterial)
	{
		Destroy();
		return;
	}

	if (bIsDestroying)
	{
		DestroyFadeElapsed += DeltaTime;
		const float Alpha = DestroyFadeDuration > KINDA_SMALL_NUMBER
			? FMath::Clamp(DestroyFadeElapsed / DestroyFadeDuration, 0.f, 1.f)
			: 1.f;

		DynamicMaterial->SetScalarParameterValue(OpacityParameterName, FMath::Lerp(FadeMaxOpacity, 0.f, Alpha));
		SetActorScale3D(FVector(FMath::Lerp(1.f, DestroyExpandScale, Alpha)));

		if (Alpha >= 1.f)
		{
			Destroy();
		}
		return;
	}

	FadeElapsed += DeltaTime;
	const float FadeAlpha = FadeDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp(FadeElapsed / FadeDuration, 0.f, 1.f)
		: 1.f;
	DynamicMaterial->SetScalarParameterValue(OpacityParameterName, FadeAlpha * FadeMaxOpacity);

	float FillAlpha = 1.f;
	if (bUseFillProgress)
	{
		FillElapsed += DeltaTime;
		FillAlpha = FillDuration > KINDA_SMALL_NUMBER
			? FMath::Clamp(FillElapsed / FillDuration, 0.f, 1.f)
			: 1.f;

		DynamicMaterial->SetScalarParameterValue(FillProgressParameterName, FillAlpha);

		const float WarningRange = FMath::Max(1.f - WarningStartProgress, KINDA_SMALL_NUMBER);
		const float WarningAlpha = FMath::Clamp((FillAlpha - WarningStartProgress) / WarningRange, 0.f, 1.f);
		const float Pulse = WarningAlpha * (0.5f + 0.5f * FMath::Sin(FillElapsed * WarningPulseFrequency * TWO_PI));
		DynamicMaterial->SetScalarParameterValue(WarningPulseParameterName, Pulse);

		if (FillAlpha >= 1.f)
		{
			bUseFillProgress = false;
		}
	}

	if (FadeAlpha >= 1.f && !bUseFillProgress)
	{
		SetActorTickEnabled(false);
	}
}

void AMA_TelegraphActor::InitializeTelegraph(UMaterialInterface* InMaterial, const FVector2D& InHalfExtent,
	float InHeightOffset)
{
	SetActorScale3D(FVector::OneVector);

	if (InMaterial)
	{
		DynamicMaterial = UMaterialInstanceDynamic::Create(InMaterial, this);
		DynamicMaterial->SetScalarParameterValue(OpacityParameterName, 0.f);
		DynamicMaterial->SetScalarParameterValue(FillProgressParameterName, 1.f);
		DynamicMaterial->SetScalarParameterValue(WarningPulseParameterName, 0.f);
		DecalComp->SetDecalMaterial(DynamicMaterial);
	}

	BaseDecalSize = FVector(DecalThickness, InHalfExtent.X, InHalfExtent.Y);
	DecalComp->DecalSize = BaseDecalSize;

	AddActorWorldOffset(FVector(0.f, 0.f, InHeightOffset));

	FadeElapsed = 0.f;
	FillElapsed = 0.f;
	FillDuration = 0.f;
	bUseFillProgress = false;
	bIsDestroying = false;
	SetActorTickEnabled(true);
}

void AMA_TelegraphActor::UpdateTelegraph(const FVector& InLocation, const FRotator& InRotation,
	const FVector2D& InHalfExtent)
{
	SetActorLocationAndRotation(InLocation, InRotation);

	BaseDecalSize = FVector(DecalThickness, InHalfExtent.X, InHalfExtent.Y);
	DecalComp->DecalSize = BaseDecalSize;
}

void AMA_TelegraphActor::StartFillProgress(float InDuration)
{
	if (!DynamicMaterial)
	{
		return;
	}

	FillElapsed = 0.f;
	FillDuration = FMath::Max(InDuration, 0.f);
	bUseFillProgress = FillDuration > KINDA_SMALL_NUMBER;

	DynamicMaterial->SetScalarParameterValue(FillProgressParameterName, bUseFillProgress ? 0.f : 1.f);
	DynamicMaterial->SetScalarParameterValue(WarningPulseParameterName, 0.f);
	SetActorTickEnabled(true);
}

void AMA_TelegraphActor::DestroyTelegraph()
{
	bIsDestroying = true;
	DestroyFadeElapsed = 0.f;
	SetActorTickEnabled(true);
}
