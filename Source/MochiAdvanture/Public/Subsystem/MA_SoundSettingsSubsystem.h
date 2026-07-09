#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MA_SoundSettingsSubsystem.generated.h"

class USoundMix;
class USoundClass;

UCLASS()
class MOCHIADVANTURE_API UMA_SoundSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetMasterVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetBGMVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void SetSFXVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Sound")
	void Save();

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetMasterVolume() const { return MasterVolume; }

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetBGMVolume() const { return BGMVolume; }

	UFUNCTION(BlueprintPure, Category = "Settings|Sound")
	float GetSFXVolume() const { return SFXVolume; }

private:
	float MasterVolume = 1.0f;
	float BGMVolume    = 1.0f;
	float SFXVolume    = 1.0f;

	UPROPERTY()
	TObjectPtr<USoundMix> CachedSoundMix;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedMasterClass;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedBGMClass;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedSFXClass;

	void LoadVolumes();
	void ApplyAll(UWorld* World);
	void ApplyVolume(UWorld* World, USoundClass* SoundClass, float Volume);
	void RestoreBGMPlaybackIfAudible();

	void OnMapLoaded(UWorld* LoadedWorld);
};
