#include "Player/Components/MA_CameraEffectComponent.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/MA_GeneralSettingsSubsystem.h"

namespace
{
	const FName ChargeCameraArmOffsetName(TEXT("ChargeCameraEffect"));
	const FName KillCameraArmOffsetName(TEXT("KillCameraZoom"));
}

UMA_CameraEffectComponent::UMA_CameraEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMA_CameraEffectComponent::BeginPlay()
{
	Super::BeginPlay();
	CacheSpringArm();
	CacheCamera();

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			bCameraLookAheadEnabled = GeneralSettings->IsCameraLookAheadEnabled();
			GeneralSettings->OnCameraLookAheadEnabledChanged.RemoveAll(this);
			GeneralSettings->OnCameraLookAheadEnabledChanged.AddUObject(this, &UMA_CameraEffectComponent::HandleCameraLookAheadSettingChanged);
		}
	}

	RefreshTickEnabled();
}

void UMA_CameraEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			GeneralSettings->OnCameraLookAheadEnabledChanged.RemoveAll(this);
		}
	}

	ClearChargeShake();
	ClearArmLengthOffset(ChargeCameraArmOffsetName);
	ClearArmLengthOffset(KillCameraArmOffsetName);
	Super::EndPlay(EndPlayReason);
}

void UMA_CameraEffectComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateKillCameraZoom(DeltaTime);

	if (bChargeActive)
	{
		ChargeElapsed += DeltaTime;
		ChargeShakeTime += DeltaTime;

		const float Duration = FMath::Max(ChargeDuration, KINDA_SMALL_NUMBER);
		const float LinearAlpha = FMath::Clamp(ChargeElapsed / Duration, 0.f, 1.f);
		const float EffectAlpha = FMath::Pow(LinearAlpha, FMath::Max(ChargeSettings.ChargeEasePower, 0.1f));

		CurrentChargeArmOffset = ChargeSettings.ArmLengthOffset * EffectAlpha;
		CurrentChargeShakeStrength = EffectAlpha;

		SetArmLengthOffset(ChargeCameraArmOffsetName, CurrentChargeArmOffset);
		ApplyChargeShake(CurrentChargeShakeStrength);
	}
	else if (bChargeRecovering)
	{
		RecoveryElapsed += DeltaTime;
		ChargeShakeTime += DeltaTime;

		const float Duration = FMath::Max(ChargeSettings.RecoveryDuration, KINDA_SMALL_NUMBER);
		const float LinearAlpha = FMath::Clamp(RecoveryElapsed / Duration, 0.f, 1.f);
		const float EaseOutAlpha = 1.f - FMath::Pow(1.f - LinearAlpha, FMath::Max(ChargeSettings.RecoveryEasePower, 0.1f));

		CurrentChargeArmOffset = FMath::Lerp(RecoveryStartArmOffset, 0.f, EaseOutAlpha);
		CurrentChargeShakeStrength = FMath::Lerp(RecoveryStartShakeStrength, 0.f, EaseOutAlpha);

		SetArmLengthOffset(ChargeCameraArmOffsetName, CurrentChargeArmOffset);
		ApplyChargeShake(CurrentChargeShakeStrength);

		if (LinearAlpha >= 1.f)
		{
			bChargeRecovering = false;
			CurrentChargeArmOffset = 0.f;
			CurrentChargeShakeStrength = 0.f;
			ClearArmLengthOffset(ChargeCameraArmOffsetName);
			ClearChargeShake();
			RefreshTickEnabled();
		}
	}

	UpdateCameraLookAhead(DeltaTime);
}

void UMA_CameraEffectComponent::ShakeCamera(TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale)
{
	StartCameraShake(ShakeClass, ShakeScale);
}

UCameraShakeBase* UMA_CameraEffectComponent::StartCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale)
{
	if (!ShakeClass) return nullptr;

	APlayerController* PC = nullptr;
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		PC = Cast<APlayerController>(OwnerPawn->GetController());
	}

	if (!PC)
	{
		PC = UGameplayStatics::GetPlayerController(this, 0);
	}

	if (!PC || !PC->PlayerCameraManager) return nullptr;

	return PC->PlayerCameraManager->StartCameraShake(ShakeClass, ShakeScale);
}

void UMA_CameraEffectComponent::StopCameraShake(UCameraShakeBase* ShakeInstance, bool bImmediately)
{
	if (!IsValid(ShakeInstance)) return;

	if (APlayerCameraManager* CameraManager = ShakeInstance->GetCameraManager())
	{
		CameraManager->StopCameraShake(ShakeInstance, bImmediately);
	}
}

void UMA_CameraEffectComponent::SetArmLengthOffset(FName OffsetName, float Offset)
{
	if (OffsetName.IsNone()) return;

	ArmLengthOffsets.FindOrAdd(OffsetName) = Offset;
	ApplyArmLength();
}

void UMA_CameraEffectComponent::ClearArmLengthOffset(FName OffsetName)
{
	if (OffsetName.IsNone()) return;

	ArmLengthOffsets.Remove(OffsetName);
	ApplyArmLength();
}

void UMA_CameraEffectComponent::StartChargeCameraEffect(float InChargeDuration, const FMAChargeCameraEffectSettings& Settings)
{
	ChargeSettings = Settings;
	ChargeDuration = FMath::Max(InChargeDuration, KINDA_SMALL_NUMBER);
	ChargeElapsed = 0.f;
	ChargeShakeTime = 0.f;
	CurrentChargeArmOffset = 0.f;
	CurrentChargeShakeStrength = 0.f;
	RecoveryElapsed = 0.f;
	RecoveryStartArmOffset = 0.f;
	RecoveryStartShakeStrength = 0.f;
	bChargeActive = true;
	bChargeRecovering = false;

	CacheSpringArm();
	CacheCamera();
	SetArmLengthOffset(ChargeCameraArmOffsetName, 0.f);
	ClearChargeShake();
	RefreshTickEnabled();
}

void UMA_CameraEffectComponent::StopChargeCameraEffect()
{
	if (!bChargeActive && !bChargeRecovering)
	{
		return;
	}

	bChargeActive = false;

	if (ChargeSettings.RecoveryDuration <= 0.f)
	{
		bChargeRecovering = false;
		CurrentChargeArmOffset = 0.f;
		CurrentChargeShakeStrength = 0.f;
		ClearArmLengthOffset(ChargeCameraArmOffsetName);
		ClearChargeShake();
		RefreshTickEnabled();
		return;
	}

	RecoveryElapsed = 0.f;
	RecoveryStartArmOffset = CurrentChargeArmOffset;
	RecoveryStartShakeStrength = CurrentChargeShakeStrength;
	bChargeRecovering = true;
	RefreshTickEnabled();
}

void UMA_CameraEffectComponent::PlayKillCameraZoom()
{
	CacheSpringArm();
	if (!SpringArm)
	{
		return;
	}

	KillZoomElapsed = 0.f;
	KillZoomStartArmOffset = KillCameraZoomArmLengthOffset;
	CurrentKillZoomArmOffset = KillCameraZoomArmLengthOffset;
	bKillZoomRecovering = !FMath::IsNearlyZero(KillCameraZoomArmLengthOffset);

	SetArmLengthOffset(KillCameraArmOffsetName, CurrentKillZoomArmOffset);

	if (KillCameraZoomRecoveryDuration <= 0.f)
	{
		bKillZoomRecovering = false;
		CurrentKillZoomArmOffset = 0.f;
		ClearArmLengthOffset(KillCameraArmOffsetName);
	}

	RefreshTickEnabled();
}

void UMA_CameraEffectComponent::CacheSpringArm()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	SpringArm = Owner->FindComponentByClass<USpringArmComponent>();
	if (!SpringArm)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraEffectComponent] SpringArm not found on owner: %s"), *Owner->GetName());
		return;
	}

	if (!bHasCachedBaseArmLength)
	{
		BaseArmLength = SpringArm->TargetArmLength;
		bHasCachedBaseArmLength = true;
	}

	if (!bHasCachedDefaultSocketOffset)
	{
		DefaultSocketOffset = SpringArm->SocketOffset;
		bHasCachedDefaultSocketOffset = true;
	}

	ApplyArmLength();
}

void UMA_CameraEffectComponent::CacheCamera()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	Camera = Owner->FindComponentByClass<UCameraComponent>();
	if (!Camera)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraEffectComponent] Camera not found on owner: %s"), *Owner->GetName());
		return;
	}

	if (!bHasCachedBaseCameraTransform)
	{
		BaseCameraRelativeLocation = Camera->GetRelativeLocation();
		BaseCameraRelativeRotation = Camera->GetRelativeRotation();
		bHasCachedBaseCameraTransform = true;
	}
}

void UMA_CameraEffectComponent::ApplyArmLength()
{
	if (!SpringArm)
	{
		CacheSpringArm();
	}
	if (!SpringArm) return;

	float TotalOffset = 0.f;
	for (const TPair<FName, float>& Pair : ArmLengthOffsets)
	{
		TotalOffset += Pair.Value;
	}

	SpringArm->TargetArmLength = BaseArmLength + TotalOffset;
}

void UMA_CameraEffectComponent::UpdateCameraLookAhead(float DeltaTime)
{
	if (!SpringArm)
	{
		CacheSpringArm();
	}
	if (!SpringArm) return;

	FVector TargetOffset = DefaultSocketOffset;
	TryBuildLookAheadTargetOffset(TargetOffset);

	const float InterpSpeed = FMath::Max(LookAheadInterpSpeed, 0.f);
	SpringArm->SocketOffset = InterpSpeed <= 0.f
		? TargetOffset
		: FMath::VInterpTo(SpringArm->SocketOffset, TargetOffset, DeltaTime, InterpSpeed);

	if (SpringArm->SocketOffset.Equals(TargetOffset, 0.01f))
	{
		SpringArm->SocketOffset = TargetOffset;
	}

	if (!bCameraLookAheadEnabled)
	{
		RefreshTickEnabled();
	}
}

bool UMA_CameraEffectComponent::TryBuildLookAheadTargetOffset(FVector& OutTargetOffset) const
{
	OutTargetOffset = DefaultSocketOffset;

	if (!SpringArm || !bCameraLookAheadEnabled)
	{
		return false;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (!PC)
	{
		return false;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PC->GetViewportSize(ViewportSizeX, ViewportSizeY);
	if (ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return false;
	}

	const float NormX = (MouseX / ViewportSizeX - 0.5f) * 2.f;
	const float NormY = (MouseY / ViewportSizeY - 0.5f) * 2.f;

	float LookAheadScale = 1.f;
	if (LookAheadZoomCompensationStrength > 0.f)
	{
		const float CurrentArmLength = SpringArm->TargetArmLength;
		if (BaseArmLength > KINDA_SMALL_NUMBER && CurrentArmLength > KINDA_SMALL_NUMBER && CurrentArmLength < BaseArmLength)
		{
			const float ZoomScale = BaseArmLength / CurrentArmLength;
			LookAheadScale = FMath::Lerp(
				1.f,
				ZoomScale,
				FMath::Clamp(LookAheadZoomCompensationStrength, 0.f, 1.f)
			);
		}
	}

	OutTargetOffset.Y += NormX * LookAheadRight * LookAheadScale;
	OutTargetOffset.Z += -NormY * LookAheadForward * LookAheadScale;
	return true;
}

void UMA_CameraEffectComponent::ApplyChargeShake(float Strength)
{
	if (!Camera)
	{
		CacheCamera();
	}
	if (!Camera) return;

	const float ClampedStrength = FMath::Clamp(Strength, 0.f, 1.f);
	const float Frequency = FMath::Max(ChargeSettings.ShakeFrequency, 0.1f);
	const float Time = ChargeShakeTime * Frequency * 2.f * PI;
	const float LocationAmount = ChargeSettings.MaxLocationShake * ClampedStrength;
	const float RotationAmount = ChargeSettings.MaxRotationShake * ClampedStrength;

	const FVector LocationOffset(
		FMath::Sin(Time) * LocationAmount,
		FMath::Sin(Time * 0.73f + 1.7f) * LocationAmount,
		FMath::Sin(Time * 1.19f + 2.4f) * LocationAmount * 0.35f
	);

	const FRotator RotationOffset(
		FMath::Sin(Time * 0.67f + 0.8f) * RotationAmount,
		FMath::Sin(Time * 0.91f + 2.1f) * RotationAmount,
		FMath::Sin(Time * 1.13f + 3.2f) * RotationAmount
	);

	Camera->SetRelativeLocation(BaseCameraRelativeLocation + LocationOffset);
	Camera->SetRelativeRotation(BaseCameraRelativeRotation + RotationOffset);
}

void UMA_CameraEffectComponent::ClearChargeShake()
{
	if (!Camera)
	{
		CacheCamera();
	}
	if (!Camera) return;

	Camera->SetRelativeLocation(BaseCameraRelativeLocation);
	Camera->SetRelativeRotation(BaseCameraRelativeRotation);
}

void UMA_CameraEffectComponent::UpdateKillCameraZoom(float DeltaTime)
{
	if (!bKillZoomRecovering)
	{
		return;
	}

	KillZoomElapsed += DeltaTime;

	const float Duration = FMath::Max(KillCameraZoomRecoveryDuration, KINDA_SMALL_NUMBER);
	const float LinearAlpha = FMath::Clamp(KillZoomElapsed / Duration, 0.f, 1.f);
	const float EaseOutAlpha = 1.f - FMath::Pow(1.f - LinearAlpha, FMath::Max(KillCameraZoomRecoveryEasePower, 0.1f));

	CurrentKillZoomArmOffset = FMath::Lerp(KillZoomStartArmOffset, 0.f, EaseOutAlpha);
	SetArmLengthOffset(KillCameraArmOffsetName, CurrentKillZoomArmOffset);

	if (LinearAlpha >= 1.f)
	{
		bKillZoomRecovering = false;
		CurrentKillZoomArmOffset = 0.f;
		ClearArmLengthOffset(KillCameraArmOffsetName);
		RefreshTickEnabled();
	}
}

void UMA_CameraEffectComponent::HandleCameraLookAheadSettingChanged(bool bEnabled)
{
	bCameraLookAheadEnabled = bEnabled;
	RefreshTickEnabled();
}

bool UMA_CameraEffectComponent::ShouldTickForLookAhead() const
{
	if (bCameraLookAheadEnabled)
	{
		return true;
	}

	return SpringArm && !SpringArm->SocketOffset.Equals(DefaultSocketOffset, 0.01f);
}

void UMA_CameraEffectComponent::RefreshTickEnabled()
{
	SetComponentTickEnabled(bChargeActive || bChargeRecovering || bKillZoomRecovering || ShouldTickForLookAhead());
}
