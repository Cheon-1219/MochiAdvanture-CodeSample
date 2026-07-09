#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_EnemyHealthBarWidget.generated.h"

class UProgressBar;

UCLASS()
class MOCHIADVANTURE_API UMA_EnemyHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** TakeDamage 이후 체력바 값 갱신. 페이드 중이면 즉시 복원. */
	void UpdateHealth(float Current, float Max);

	/** 체력바 페이드 아웃 시작. HideDelay 타이머 만료 시 호출. */
	void StartFadeOut();

	/** 사망 시 체력바가 0이 되었음을 강하게 보여준 뒤 사라지는 전용 연출. */
	void PlayDeathAnimation();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 메인 체력바. 피격 시 즉시 갱신. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	/** 잔상 체력바. HealthBar 뒤에 배치, 천천히 따라옴. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> DelayedHealthBar;

	/** 잔상 바가 메인 바를 따라잡는 속도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar")
	float DrainSpeed = 1.5f;

	/** 잔상 바가 목표값에 충분히 가까워졌을 때 즉시 맞춰주는 허용 오차. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DelayedPercentSnapTolerance = 0.001f;

	/** 페이드 아웃 지속 시간 (초). */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar")
	float FadeOutDuration = 0.5f;

	/** 사망 연출 전체 지속 시간 (초). 일반 페이드아웃보다 짧고 강하게 처리한다. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	float DeathAnimationDuration = 0.48f;

	/** 사망 직후 체력바가 튀는 최대 스케일. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	FVector2D DeathPopScale = FVector2D(1.28f, 1.45f);

	/** 사망 Pop 이후 잠깐 버티는 중간 스케일. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	FVector2D DeathHoldScale = FVector2D(1.08f, 0.82f);

	/** 사망 연출 마지막에 납작하게 눌리는 스케일. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	FVector2D DeathCollapseScale = FVector2D(1.15f, 0.08f);

	/** 사망 연출에서 Pop 구간이 끝나는 정규화 시간. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.01", ClampMax = "0.85"))
	float DeathPopEndAlpha = 0.18f;

	/** 사망 연출에서 Collapse 구간이 시작되는 정규화 시간. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.02", ClampMax = "0.95"))
	float DeathCollapseStartAlpha = 0.48f;

	/** Pop 구간 EaseOut 강도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.1"))
	float DeathPopEasePower = 3.f;

	/** Hold 구간 EaseOut 강도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.1"))
	float DeathHoldEasePower = 2.f;

	/** Collapse 구간 EaseIn 강도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.1"))
	float DeathCollapseEasePower = 2.5f;

	/** 사망 플래시 색. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	FLinearColor DeathFlashColor = FLinearColor(1.f, 0.08f, 0.03f, 1.f);

	/** 사망 플래시가 원래 색으로 돌아오는 정규화 시간. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float DeathFlashEndAlpha = 0.35f;

	/** 사망 연출 중 아래로 떨어지는 거리(px). */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar|Death")
	float DeathDropDistance = 10.f;

private:
	void CacheInitialVisuals();
	void RestoreBaseVisuals();
	void SetBarFillColor(const FLinearColor& InHealthColor, const FLinearColor& InDelayedColor);

	float TargetPercent  = 1.f;
	float DelayedPercent = 1.f;

	bool  bFadingOut   = false;
	float FadeElapsed  = 0.f;

	bool bDeathAnimating = false;
	float DeathElapsed = 0.f;
	bool bCachedInitialVisuals = false;
	FLinearColor InitialHealthBarColor = FLinearColor::White;
	FLinearColor InitialDelayedHealthBarColor = FLinearColor::White;
};
