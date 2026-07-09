#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_GeneralSettingsWidget.generated.h"

class UMA_GeneralSettingsSubsystem;

UCLASS()
class MOCHIADVANTURE_API UMA_GeneralSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetCameraLookAheadEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsCameraLookAheadEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetAutoAimEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsAutoAimEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetOutlinePostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsOutlinePostProcessEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetPixelatePostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsPixelatePostProcessEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetHitStopPostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsHitStopPostProcessEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void SetLowHealthPostProcessEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|General")
	bool IsLowHealthPostProcessEnabled() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|General")
	void Save();

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Settings|General")
	void OnSettingsLoaded(
		bool bCameraLookAheadEnabled,
		bool bAutoAimEnabled,
		bool bOutlinePostProcessEnabled,
		bool bPixelatePostProcessEnabled,
		bool bHitStopPostProcessEnabled,
		bool bLowHealthPostProcessEnabled);

private:
	UMA_GeneralSettingsSubsystem* GetGeneralSubsystem() const;
};
