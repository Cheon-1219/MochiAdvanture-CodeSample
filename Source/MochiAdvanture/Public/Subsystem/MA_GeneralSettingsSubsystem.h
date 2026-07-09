#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MA_GeneralSettingsSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralCameraLookAheadChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralAutoAimChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralOutlinePostProcessChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralPixelatePostProcessChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralHitStopPostProcessChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FMAGeneralLowHealthPostProcessChanged, bool);

UCLASS()
class MOCHIADVANTURE_API UMA_GeneralSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetCameraLookAheadEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsCameraLookAheadEnabled() const { return bCameraLookAheadEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetAutoAimEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsAutoAimEnabled() const { return bAutoAimEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetOutlinePostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsOutlinePostProcessEnabled() const { return bOutlinePostProcessEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetPixelatePostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsPixelatePostProcessEnabled() const { return bPixelatePostProcessEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetHitStopPostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsHitStopPostProcessEnabled() const { return bHitStopPostProcessEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetLowHealthPostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsLowHealthPostProcessEnabled() const { return bLowHealthPostProcessEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void Save();

	FMAGeneralCameraLookAheadChanged OnCameraLookAheadEnabledChanged;
	FMAGeneralAutoAimChanged OnAutoAimEnabledChanged;
	FMAGeneralOutlinePostProcessChanged OnOutlinePostProcessEnabledChanged;
	FMAGeneralPixelatePostProcessChanged OnPixelatePostProcessEnabledChanged;
	FMAGeneralHitStopPostProcessChanged OnHitStopPostProcessEnabledChanged;
	FMAGeneralLowHealthPostProcessChanged OnLowHealthPostProcessEnabledChanged;

private:
	bool bCameraLookAheadEnabled = true;
	bool bAutoAimEnabled = false;
	bool bOutlinePostProcessEnabled = true;
	bool bPixelatePostProcessEnabled = false;
	bool bHitStopPostProcessEnabled = true;
	bool bLowHealthPostProcessEnabled = true;

	void LoadSettings();
};
