// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MA_BossHealthWidget.h"

#include "AI/MA_AICharacterBase.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UMA_BossHealthWidget::InitializeBoss(AMA_AICharacterBase* InBoss)
{
	ReleaseBoss();

	if (!IsValid(InBoss))
	{
		return;
	}

	TrackedBoss = InBoss;
	TrackedBoss->OnBossHealthChanged.AddDynamic(this, &UMA_BossHealthWidget::HandleBossHealthChanged);

	const FAICharacterStatsSet& Stats = TrackedBoss->GetAIStats();
	if (BossNameText)
	{
		BossNameText->SetText(Stats.DisplayName);
	}

	HandleBossHealthChanged(Stats.Health, Stats.MaxHealth);
}

void UMA_BossHealthWidget::ReleaseBoss()
{
	if (TrackedBoss)
	{
		TrackedBoss->OnBossHealthChanged.RemoveDynamic(this, &UMA_BossHealthWidget::HandleBossHealthChanged);
		TrackedBoss = nullptr;
	}
}

void UMA_BossHealthWidget::NativeDestruct()
{
	ReleaseBoss();

	Super::NativeDestruct();
}

void UMA_BossHealthWidget::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (!BossHealthBar)
	{
		return;
	}

	const float Percent = MaxHealth > 0.f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f) : 0.f;
	BossHealthBar->SetPercent(Percent);
}
