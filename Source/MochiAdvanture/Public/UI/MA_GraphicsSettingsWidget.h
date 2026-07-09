#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_GraphicsSettingsWidget.generated.h"

/**
 * 그래픽 설정 패널.
 * UGameUserSettings를 통해 품질 프리셋, VSync, 창 모드, 해상도를 제어한다.
 * ApplyAndSave() 호출 전까지는 실제 적용되지 않는다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_GraphicsSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 품질 프리셋 설정. 0=Low, 1=Medium, 2=High, 3=Epic */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void SetQualityPreset(int32 Level);

	UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
	int32 GetQualityPreset() const;

	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void SetVSyncEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
	bool IsVSyncEnabled() const;

	/** 창 모드 설정. 0=Fullscreen, 1=WindowedFullscreen, 2=Windowed */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void SetWindowMode(int32 ModeIndex);

	UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
	int32 GetWindowMode() const;

	/** 해상도 설정. ApplyAndSave() 호출 시 적용된다. */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void SetResolution(int32 Width, int32 Height);

	/** "1920x1080" 형식 문자열로 해상도 설정. ComboBox 선택값을 그대로 넘기면 된다. */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void SetResolutionFromString(const FString& ResolutionString);

	UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
	int32 GetResolutionWidth() const;

	UFUNCTION(BlueprintPure, Category = "Settings|Graphics")
	int32 GetResolutionHeight() const;

	/** 지원되는 해상도 목록을 "1920x1080" 형식으로 반환. ComboBox 옵션에 바로 사용 가능. */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	TArray<FString> GetSupportedResolutionOptions() const;

	/** 현재 설정을 적용하고 저장한다. */
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics")
	void ApplyAndSave();

protected:
	virtual void NativeConstruct() override;

	/** 위젯 초기화 시 현재 저장된 설정값을 전달받는다. BP에서 UI 초기 상태를 설정하는 데 사용. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Settings|Graphics")
	void OnSettingsLoaded(int32 QualityPreset, bool bVSync, int32 WindowMode, int32 ResolutionWidth, int32 ResolutionHeight);

	/** 품질 프리셋이 초기화되거나 변경될 때 호출된다. BP에서 품질 버튼 활성화 상태를 갱신한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Settings|Graphics")
	void OnQualityPresetChanged(int32 QualityPreset);
};
