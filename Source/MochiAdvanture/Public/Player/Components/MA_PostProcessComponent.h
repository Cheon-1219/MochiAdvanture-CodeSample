#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MA_PostProcessComponent.generated.h"

class UPostProcessComponent;
class UMA_GeneralSettingsSubsystem;

/**
 * 플레이어 카메라에 부착되어 포스트프로세스 효과를 관리하는 컴포넌트.
 *
 * [항상 활성 — Weight 1.0 고정]
 *   Mat_SoftCartoon — 부드러운 카툰 스타일 색/명암 정리
 *   Mat_Outline  — 외곽선 렌더링 (Pixelate 전에 적용해야 도트 스타일 유지)
 *   Mat_Pixelate — 도트 픽셀화
 *
 * [트리거 기반 — MID 파라미터 "Weight" 0~1 제어]
 *   Mat_HitStop  — 피격 시 색수차 효과, Weight 1→0 페이드아웃
 *   Mat_LowHealth — 저체력 커스텀 효과 (할당 선택사항)
 *
 * 채도 감소는 내장 ColorSaturation 오버라이드로 처리하므로 Mat_LowHealth 없이도 동작.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_PostProcessComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMA_PostProcessComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * 히트스탑 포스트프로세스 발동.
	 * Weight를 1에서 시작해 Duration 동안 0으로 페이드아웃.
	 * Tick을 켜고, 완료 시 자동으로 끈다.
	 */
	UFUNCTION(BlueprintCallable, Category = "PostProcess")
	void TriggerHitStopEffect();

	/**
	 * 저체력 효과 갱신. TakeDamage마다 호출.
	 * HealthPercent < LowHealthThreshold일 때 Weight를 비례로 올리고,
	 * PPComp.ColorSaturation을 lerp(1, MinLowHealthSaturation, Weight)로 설정.
	 */
	UFUNCTION(BlueprintCallable, Category = "PostProcess")
	void UpdateLowHealthEffect(float HealthPercent);

protected:
	// ── 항상 활성 머터리얼 ──────────────────────────────────────────

	/** 부드러운 카툰 스타일 포스트프로세스. Outline보다 먼저 적용됨. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Base")
	TObjectPtr<UMaterialInterface> Mat_SoftCartoon;

	/** 외곽선 머터리얼. Pixelate보다 먼저 적용돼야 도트 스타일이 유지됨. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Base")
	TObjectPtr<UMaterialInterface> Mat_Outline;

	/** 픽셀화 머터리얼. ColorsPerChannel 파라미터로 색상 양자화 강도 조절. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Base")
	TObjectPtr<UMaterialInterface> Mat_Pixelate;

	// ── 트리거 기반 머터리얼 ────────────────────────────────────────

	/** 피격 시 색수차 효과 머터리얼. "Weight" 스칼라 파라미터(0~1)로 제어. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects")
	TObjectPtr<UMaterialInterface> Mat_HitStop;

	/** 저체력 커스텀 효과 머터리얼. 할당하지 않아도 채도 감소 효과는 동작함. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects")
	TObjectPtr<UMaterialInterface> Mat_LowHealth;

	/** 저체력 효과가 시작되는 체력 비율. 기본 40%. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowHealthThreshold = 0.4f;

	/** 체력이 0일 때의 최소 채도. 0 = 완전 무채색, 1 = 변화 없음. */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinLowHealthSaturation = 0.7f;

	/** 피격 효과 지속 시간 (초). */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects", meta = (ClampMin = "0.01"))
	float HitStopDuration = 0.15f;

	/**
	 * HitStop 페이드아웃 ease-out 지수.
	 * 1 = 선형, 2 = 부드러운 ease-out, 3+ = 더 급격히 시작해 천천히 끝남.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "PostProcess|Effects", meta = (ClampMin = "1.0", ClampMax = "5.0"))
	float HitStopEasePower = 2.f;

private:
	/** 카메라 컴포넌트를 찾아 내부 PPComp를 생성하고 블렌더블을 등록. */
	void SetupPPComponent();
	void LoadAndBindSettings();
	void UnbindSettings();
	void SetBlendableWeight(UObject* BlendableObject, float Weight);
	void ApplyOutlineSetting();
	void ApplyPixelateSetting();
	void ApplyLowHealthVisual(float HealthPercent);
	void HandleOutlinePostProcessSettingChanged(bool bEnabled);
	void HandlePixelatePostProcessSettingChanged(bool bEnabled);
	void HandleHitStopPostProcessSettingChanged(bool bEnabled);
	void HandleLowHealthPostProcessSettingChanged(bool bEnabled);

	/** 카메라에 어태치된 내부 포스트프로세스 볼륨. bUnbound=true로 전역 적용. */
	UPROPERTY()
	TObjectPtr<UPostProcessComponent> PPComp;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID_HitStop;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID_LowHealth;

	float HitStopElapsed = 0.f;
	bool  bHitStopFading = false;

	float LastHealthPercent = 1.f;
	bool bOutlinePostProcessEnabled = true;
	bool bPixelatePostProcessEnabled = true;
	bool bHitStopPostProcessEnabled = true;
	bool bLowHealthPostProcessEnabled = true;
};
