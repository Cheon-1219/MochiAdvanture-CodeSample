#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_OptionsWidget.generated.h"

class UWidget;

/**
 * 옵션 메뉴 루트 위젯.
 * 그래픽/사운드 탭 전환과 닫기를 담당한다.
 * GraphicsPanel, SoundPanel은 UMG에서 동일한 이름으로 BindWidget한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_OptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Options")
	void ShowGeneralTab();

	UFUNCTION(BlueprintCallable, Category = "Options")
	void ShowGraphicsTab();

	UFUNCTION(BlueprintCallable, Category = "Options")
	void ShowSoundTab();

	/** 옵션창을 닫는다. RemoveFromParent를 호출하기 전에 OnOptionsClosed 이벤트를 먼저 발생시킨다. */
	UFUNCTION(BlueprintCallable, Category = "Options")
	void CloseOptions();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> GraphicsPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SoundPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> GeneralPanel;

	UFUNCTION(BlueprintImplementableEvent, Category = "Options")
	void OnGeneralTabShown();

	/** 그래픽 탭이 표시될 때 호출된다. BP에서 탭 버튼 하이라이트 등에 활용. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Options")
	void OnGraphicsTabShown();

	/** 사운드 탭이 표시될 때 호출된다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Options")
	void OnSoundTabShown();

	/** CloseOptions() 직후, RemoveFromParent 전에 호출된다. BP에서 닫기 애니메이션 재생에 활용. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Options")
	void OnOptionsClosed();
};
