// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_ScreenFadeWidget.generated.h"

/**
 * 
 */

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnScreenFadeFinished);

UCLASS()
class MOCHIADVANTURE_API UMA_ScreenFadeWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintCallable)
	void PlayFadeOutAnimation();

	UFUNCTION(BlueprintCallable)
	void PlayFadeInAnimation();
	
	UFUNCTION(BlueprintCallable)
	void PlayBlackAnimation();

	UFUNCTION(BlueprintCallable)
	void NotifyFadeOutAnimationFinished();

	UFUNCTION(BlueprintCallable)
	void NotifyFadeInAnimationFinished();

	UPROPERTY(BlueprintAssignable)
	FOnScreenFadeFinished OnFadeOutFinished;

	UPROPERTY(BlueprintAssignable)
	FOnScreenFadeFinished OnFadeInFinished;

protected:
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> FadeOut;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> FadeIn;
	
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Black;
};
