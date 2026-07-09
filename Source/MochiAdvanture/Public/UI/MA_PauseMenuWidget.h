#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_PauseMenuWidget.generated.h"

class UButton;
class UMA_OptionsWidget;

UCLASS()
class MOCHIADVANTURE_API UMA_PauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "PauseMenu")
	void Resume();

	UFUNCTION(BlueprintCallable, Category = "PauseMenu")
	void OpenOptions();

	UFUNCTION(BlueprintCallable, Category = "PauseMenu")
	bool CloseOptionsIfOpen();

	UFUNCTION(BlueprintPure, Category = "PauseMenu")
	bool IsOptionsOpen() const;

	UFUNCTION(BlueprintCallable, Category = "PauseMenu")
	void ReturnToMainMenu();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> OptionsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MainMenuButton;

	UPROPERTY(EditDefaultsOnly, Category = "PauseMenu")
	TSubclassOf<UMA_OptionsWidget> OptionsWidgetClass;

	UPROPERTY()
	TObjectPtr<UMA_OptionsWidget> OptionsWidgetInstance;

	UPROPERTY(EditDefaultsOnly, Category = "PauseMenu")
	TSoftObjectPtr<UWorld> MainMenuLevel;
};
