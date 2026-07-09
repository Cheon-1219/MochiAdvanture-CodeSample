// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Components/MA_PostProcessComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/PostProcessComponent.h"
#include "Subsystem/MA_GeneralSettingsSubsystem.h"


UMA_PostProcessComponent::UMA_PostProcessComponent()
{
	// 기본적으로 Tick 비활성 — HitStop 페이드 중에만 켜진다
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMA_PostProcessComponent::BeginPlay()
{
	Super::BeginPlay();
	LoadAndBindSettings();
	SetupPPComponent();
}

void UMA_PostProcessComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindSettings();
	Super::EndPlay(EndPlayReason);
}

// ─────────────────────────────────────────────────────────────
//  Setup
// ─────────────────────────────────────────────────────────────

void UMA_PostProcessComponent::SetupPPComponent()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>();
	if (!Camera)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PostProcessComponent] Camera not found on owner: %s"), *Owner->GetName());
		return;
	}

	// UPostProcessComponent 생성 후 카메라에 어태치
	PPComp = NewObject<UPostProcessComponent>(Owner, TEXT("MA_InternalPPComp"));
	PPComp->RegisterComponent();
	PPComp->AttachToComponent(Camera, FAttachmentTransformRules::KeepRelativeTransform);
	PPComp->bUnbound = true;   // 볼륨 범위 없이 전역 적용
	PPComp->Priority = 1.f;

	// ── Base 머터리얼 (Weight=1, 항상 활성) ──────────────────────
	// SoftCartoon → Outline → Pixelate 순서: 색/명암 정리 후 외곽선을 얹고, 픽셀화가 켜져 있으면 함께 스냅
	if (Mat_SoftCartoon)
	{
		PPComp->Settings.AddBlendable(Mat_SoftCartoon, 1.f);
	}
	if (Mat_Outline)
	{
		PPComp->Settings.AddBlendable(Mat_Outline, bOutlinePostProcessEnabled ? 1.f : 0.f);
	}
	if (Mat_Pixelate)
	{
		PPComp->Settings.AddBlendable(Mat_Pixelate, bPixelatePostProcessEnabled ? 1.f : 0.f);
	}

	// ── Effect 머터리얼 — MID 생성 후 Weight=0으로 시작 ──────────
	// 블렌더블 Weight는 1로 고정하고, 실제 강도는 MID 파라미터 "Weight" 로 제어
	if (Mat_HitStop)
	{
		MID_HitStop = UMaterialInstanceDynamic::Create(Mat_HitStop, this);
		MID_HitStop->SetScalarParameterValue(TEXT("Weight"), 0.f);
		PPComp->Settings.AddBlendable(MID_HitStop, 1.f);
	}

	if (Mat_LowHealth)
	{
		MID_LowHealth = UMaterialInstanceDynamic::Create(Mat_LowHealth, this);
		MID_LowHealth->SetScalarParameterValue(TEXT("Weight"), 0.f);
		PPComp->Settings.AddBlendable(MID_LowHealth, 1.f);
	}
}

// ─────────────────────────────────────────────────────────────
//  Tick — HitStop 페이드아웃
// ─────────────────────────────────────────────────────────────

void UMA_PostProcessComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bHitStopFading) return;

	if (!bHitStopPostProcessEnabled)
	{
		if (MID_HitStop) MID_HitStop->SetScalarParameterValue(TEXT("Weight"), 0.f);
		bHitStopFading = false;
		SetComponentTickEnabled(false);
		return;
	}

	HitStopElapsed += DeltaTime;

	if (HitStopElapsed >= HitStopDuration)
	{
		if (MID_HitStop) MID_HitStop->SetScalarParameterValue(TEXT("Weight"), 0.f);
		bHitStopFading = false;
		SetComponentTickEnabled(false);
		return;
	}

	const float Alpha  = HitStopElapsed / HitStopDuration;
	const float Weight = FMath::Pow(1.f - Alpha, HitStopEasePower);
	if (MID_HitStop) MID_HitStop->SetScalarParameterValue(TEXT("Weight"), Weight);
}

// ─────────────────────────────────────────────────────────────
//  Public API
// ─────────────────────────────────────────────────────────────

void UMA_PostProcessComponent::TriggerHitStopEffect()
{
	if (!MID_HitStop || !bHitStopPostProcessEnabled) return;

	HitStopElapsed = 0.f;
	MID_HitStop->SetScalarParameterValue(TEXT("Weight"), 1.f);

	bHitStopFading = true;
	SetComponentTickEnabled(true);
}

void UMA_PostProcessComponent::UpdateLowHealthEffect(float HealthPercent)
{
	LastHealthPercent = HealthPercent;
	ApplyLowHealthVisual(HealthPercent);
}

void UMA_PostProcessComponent::LoadAndBindSettings()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			bOutlinePostProcessEnabled = GeneralSettings->IsOutlinePostProcessEnabled();
			bPixelatePostProcessEnabled = GeneralSettings->IsPixelatePostProcessEnabled();
			bHitStopPostProcessEnabled = GeneralSettings->IsHitStopPostProcessEnabled();
			bLowHealthPostProcessEnabled = GeneralSettings->IsLowHealthPostProcessEnabled();

			GeneralSettings->OnOutlinePostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnPixelatePostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnHitStopPostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnLowHealthPostProcessEnabledChanged.RemoveAll(this);

			GeneralSettings->OnOutlinePostProcessEnabledChanged.AddUObject(this, &UMA_PostProcessComponent::HandleOutlinePostProcessSettingChanged);
			GeneralSettings->OnPixelatePostProcessEnabledChanged.AddUObject(this, &UMA_PostProcessComponent::HandlePixelatePostProcessSettingChanged);
			GeneralSettings->OnHitStopPostProcessEnabledChanged.AddUObject(this, &UMA_PostProcessComponent::HandleHitStopPostProcessSettingChanged);
			GeneralSettings->OnLowHealthPostProcessEnabledChanged.AddUObject(this, &UMA_PostProcessComponent::HandleLowHealthPostProcessSettingChanged);
		}
	}
}

void UMA_PostProcessComponent::UnbindSettings()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			GeneralSettings->OnOutlinePostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnPixelatePostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnHitStopPostProcessEnabledChanged.RemoveAll(this);
			GeneralSettings->OnLowHealthPostProcessEnabledChanged.RemoveAll(this);
		}
	}
}

void UMA_PostProcessComponent::SetBlendableWeight(UObject* BlendableObject, float Weight)
{
	if (!PPComp || !BlendableObject) return;

	for (FWeightedBlendable& Blendable : PPComp->Settings.WeightedBlendables.Array)
	{
		if (Blendable.Object == BlendableObject)
		{
			Blendable.Weight = Weight;
			return;
		}
	}

	PPComp->Settings.AddBlendable(BlendableObject, Weight);
}

void UMA_PostProcessComponent::ApplyOutlineSetting()
{
	SetBlendableWeight(Mat_Outline, bOutlinePostProcessEnabled ? 1.f : 0.f);
}

void UMA_PostProcessComponent::ApplyPixelateSetting()
{
	SetBlendableWeight(Mat_Pixelate, bPixelatePostProcessEnabled ? 1.f : 0.f);
}

void UMA_PostProcessComponent::ApplyLowHealthVisual(float HealthPercent)
{
	float Weight = 0.f;
	if (bLowHealthPostProcessEnabled && HealthPercent < LowHealthThreshold)
	{
		Weight = FMath::Clamp((LowHealthThreshold - HealthPercent) / LowHealthThreshold, 0.f, 1.f);
	}

	if (MID_LowHealth)
	{
		MID_LowHealth->SetScalarParameterValue(TEXT("Weight"), Weight);
	}

	if (PPComp)
	{
		const float Saturation = FMath::Lerp(1.f, MinLowHealthSaturation, Weight);
		PPComp->Settings.bOverride_ColorSaturation = (Weight > 0.f);
		PPComp->Settings.ColorSaturation = FVector4(Saturation, Saturation, Saturation, Saturation);
	}
}

void UMA_PostProcessComponent::HandleOutlinePostProcessSettingChanged(bool bEnabled)
{
	bOutlinePostProcessEnabled = bEnabled;
	ApplyOutlineSetting();
}

void UMA_PostProcessComponent::HandlePixelatePostProcessSettingChanged(bool bEnabled)
{
	bPixelatePostProcessEnabled = bEnabled;
	ApplyPixelateSetting();
}

void UMA_PostProcessComponent::HandleHitStopPostProcessSettingChanged(bool bEnabled)
{
	bHitStopPostProcessEnabled = bEnabled;
	if (!bHitStopPostProcessEnabled)
	{
		if (MID_HitStop) MID_HitStop->SetScalarParameterValue(TEXT("Weight"), 0.f);
		bHitStopFading = false;
		SetComponentTickEnabled(false);
	}
}

void UMA_PostProcessComponent::HandleLowHealthPostProcessSettingChanged(bool bEnabled)
{
	bLowHealthPostProcessEnabled = bEnabled;
	ApplyLowHealthVisual(LastHealthPercent);
}
