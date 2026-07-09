#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MA_CameraEffectComponent.generated.h"

class UCameraComponent;
class UCameraShakeBase;
class USpringArmComponent;

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMAChargeCameraEffectSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ToolTip = "풀차지 시 SpringArm TargetArmLength에 더할 값입니다. 음수면 화면이 확대됩니다."))
	float ArmLengthOffset = -120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.0", ToolTip = "풀차지 시 카메라 상대 위치 흔들림 최대 크기입니다."))
	float MaxLocationShake = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.0", ToolTip = "풀차지 시 카메라 상대 회전 흔들림 최대 각도입니다."))
	float MaxRotationShake = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.1", ToolTip = "차지 흔들림 주파수입니다."))
	float ShakeFrequency = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.1", ToolTip = "차지 중 강도가 올라가는 곡선입니다. 1은 선형, 2 이상은 후반에 더 강해집니다."))
	float ChargeEasePower = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.0", ToolTip = "NotifyEnd 이후 원상복구까지 걸리는 시간입니다."))
	float RecoveryDuration = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge Camera", meta = (ClampMin = "0.1", ToolTip = "복구 곡선입니다. 1은 선형, 2 이상은 초반에 더 빠르게 약해집니다."))
	float RecoveryEasePower = 2.f;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_CameraEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMA_CameraEffectComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Camera Effects")
	void ShakeCamera(TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Camera Effects")
	UCameraShakeBase* StartCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float ShakeScale = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Camera Effects")
	void StopCameraShake(UCameraShakeBase* ShakeInstance, bool bImmediately = false);

	UFUNCTION(BlueprintCallable, Category = "Camera Effects")
	void SetArmLengthOffset(FName OffsetName, float Offset);

	UFUNCTION(BlueprintCallable, Category = "Camera Effects")
	void ClearArmLengthOffset(FName OffsetName);

	UFUNCTION(BlueprintPure, Category = "Camera Effects")
	float GetBaseArmLength() const { return BaseArmLength; }

	UFUNCTION(BlueprintCallable, Category = "Camera Effects|Charge")
	void StartChargeCameraEffect(float ChargeDuration, const FMAChargeCameraEffectSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Camera Effects|Charge")
	void StopChargeCameraEffect();

	UFUNCTION(BlueprintCallable, Category = "Camera Effects|Kill")
	void PlayKillCameraZoom();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|LookAhead")
	float LookAheadForward = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|LookAhead")
	float LookAheadRight = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|LookAhead", meta = (ClampMin = "0.0"))
	float LookAheadInterpSpeed = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|LookAhead", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LookAheadZoomCompensationStrength = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|Kill", meta = (ToolTip = "적 처치 시 SpringArm TargetArmLength에 더할 값입니다. 음수면 화면이 확대됩니다."))
	float KillCameraZoomArmLengthOffset = -45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|Kill", meta = (ClampMin = "0.0", ToolTip = "적 처치 줌이 원상복구되는 시간입니다."))
	float KillCameraZoomRecoveryDuration = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Effects|Kill", meta = (ClampMin = "0.1", ToolTip = "적 처치 줌 복구 곡선입니다. 1은 선형, 2 이상은 초반에 더 빠르게 돌아옵니다."))
	float KillCameraZoomRecoveryEasePower = 2.f;

private:
	void CacheSpringArm();
	void CacheCamera();
	void ApplyArmLength();
	void UpdateCameraLookAhead(float DeltaTime);
	bool TryBuildLookAheadTargetOffset(FVector& OutTargetOffset) const;
	void ApplyChargeShake(float Strength);
	void ClearChargeShake();
	void UpdateKillCameraZoom(float DeltaTime);
	void HandleCameraLookAheadSettingChanged(bool bEnabled);
	bool ShouldTickForLookAhead() const;
	void RefreshTickEnabled();

	UPROPERTY()
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	float BaseArmLength = 0.f;
	FVector DefaultSocketOffset = FVector::ZeroVector;
	FVector BaseCameraRelativeLocation = FVector::ZeroVector;
	FRotator BaseCameraRelativeRotation = FRotator::ZeroRotator;
	bool bHasCachedBaseArmLength = false;
	bool bHasCachedDefaultSocketOffset = false;
	bool bHasCachedBaseCameraTransform = false;
	bool bCameraLookAheadEnabled = true;

	UPROPERTY()
	TMap<FName, float> ArmLengthOffsets;

	FMAChargeCameraEffectSettings ChargeSettings;
	float ChargeDuration = 0.f;
	float ChargeElapsed = 0.f;
	float ChargeShakeTime = 0.f;
	float CurrentChargeArmOffset = 0.f;
	float CurrentChargeShakeStrength = 0.f;
	bool bChargeActive = false;

	float RecoveryElapsed = 0.f;
	float RecoveryStartArmOffset = 0.f;
	float RecoveryStartShakeStrength = 0.f;
	bool bChargeRecovering = false;

	float KillZoomElapsed = 0.f;
	float KillZoomStartArmOffset = 0.f;
	float CurrentKillZoomArmOffset = 0.f;
	bool bKillZoomRecovering = false;
};
