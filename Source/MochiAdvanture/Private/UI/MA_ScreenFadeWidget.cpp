// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MA_ScreenFadeWidget.h"

void UMA_ScreenFadeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMA_ScreenFadeWidget::PlayFadeOutAnimation()
{
	if (FadeOut)
	{
		PlayAnimation(FadeOut);
		return;
	}

	NotifyFadeOutAnimationFinished();
}

void UMA_ScreenFadeWidget::PlayFadeInAnimation()
{
	if (FadeIn)
	{
		PlayAnimation(FadeIn);
		return;
	}

	NotifyFadeInAnimationFinished();
}

void UMA_ScreenFadeWidget::PlayBlackAnimation()
{
	if (Black)
	{
		PlayAnimation(Black);
		return;
	}
	
	NotifyFadeOutAnimationFinished();
}

void UMA_ScreenFadeWidget::NotifyFadeOutAnimationFinished()
{
	OnFadeOutFinished.Broadcast();
}

void UMA_ScreenFadeWidget::NotifyFadeInAnimationFinished()
{
	OnFadeInFinished.Broadcast();
}