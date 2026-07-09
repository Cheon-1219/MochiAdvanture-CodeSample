#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_SoundSettingsWidget.generated.h"

class UMA_SoundSettingsSubsystem;

UCLASS()
class MOCHIADVANTURE_API UMA_SoundSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetMasterVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetBGMVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetSFXVolume(float Volume);

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetMasterVolume() const;

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetBGMVolume() const;

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetSFXVolume() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void Save();

protected:
	virtual void NativeConstruct() override;

	/** 저장된 볼륨 값을 로드한 뒤 호출된다. BP에서 슬라이더 초기값 설정에 사용. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Settings|Sound")
	void OnSettingsLoaded(float Master, float BGM, float SFX);

private:
	UMA_SoundSettingsSubsystem* GetSoundSubsystem() const;
};
