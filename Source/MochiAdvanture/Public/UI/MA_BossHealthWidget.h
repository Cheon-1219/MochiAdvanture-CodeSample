// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_BossHealthWidget.generated.h"

class AMA_AICharacterBase;
class UProgressBar;
class UTextBlock;

/**
 * 보스전 중에만 Viewport에 올라가는 보스 체력 UI.
 * 생성/제거 책임은 PlayerController가 가지며, 이 위젯은 보스 체력 델리게이트 구독과 표시만 담당한다.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_BossHealthWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Boss")
	void InitializeBoss(AMA_AICharacterBase* InBoss);

	UFUNCTION(BlueprintCallable, Category = "Boss")
	void ReleaseBoss();

protected:
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BossHealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BossNameText;

	UFUNCTION()
	void HandleBossHealthChanged(float CurrentHealth, float MaxHealth);

private:
	UPROPERTY()
	TObjectPtr<AMA_AICharacterBase> TrackedBoss;
};
