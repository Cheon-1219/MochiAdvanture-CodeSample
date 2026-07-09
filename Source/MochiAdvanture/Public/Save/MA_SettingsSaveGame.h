#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MA_SettingsSaveGame.generated.h"

UCLASS()
class MOCHIADVANTURE_API UMA_SettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() float MasterVolume = 0.5f;
	UPROPERTY() float BGMVolume    = 1.0f;
	UPROPERTY() float SFXVolume    = 1.0f;

	UPROPERTY() bool bCameraLookAheadEnabled = true;
	UPROPERTY() bool bAutoAimEnabled = false;
	UPROPERTY() bool bOutlinePostProcessEnabled = true;
	UPROPERTY() bool bPixelatePostProcessEnabled = false;
	UPROPERTY() bool bHitStopPostProcessEnabled = true;
	UPROPERTY() bool bLowHealthPostProcessEnabled = true;
};
