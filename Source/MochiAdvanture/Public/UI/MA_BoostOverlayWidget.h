#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MA_BoostOverlayWidget.generated.h"

class UImage;
class UMaterialInstanceDynamic;
class UMaterialInterface;

DECLARE_MULTICAST_DELEGATE_OneParam(FMABoostOverlayFinished, UMA_BoostOverlayWidget*);

/**
 * Boost 발동/갱신/종료 화면 테두리 연출용 Widget BP 부모.
 * WBP는 BorderImage 하나와 UI 머터리얼만 제공하고, 색/강도/갱신/종료 애니메이션은 C++에서 구동한다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_BoostOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FMABoostOverlayFinished OnOverlayFinished;

	/** Boost 발동 또는 갱신 시 호출된다. bRefresh가 true면 이미 켜진 Boost의 지속시간 갱신 연출로 사용한다. */
	UFUNCTION(BlueprintCallable, Category = "Boost Overlay", meta = (ToolTip = "Boost 발동 또는 갱신 시 호출됩니다. bRefresh가 true이면 이미 켜진 Boost의 지속시간 갱신 연출로 사용합니다."))
	void PlayBoostOverlay(FLinearColor Color, float Intensity, bool bRefresh);

	/** Boost 종료 시 호출된다. WBP에서는 테두리를 부드럽게 사라지게 하거나 즉시 숨길 수 있다. */
	UFUNCTION(BlueprintCallable, Category = "Boost Overlay", meta = (ToolTip = "Boost 종료 시 호출됩니다. Intensity와 화면 덮임 양이 부드럽게 줄어들며 사라집니다."))
	void StopBoostOverlay();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 화면 전체를 덮는 Image. WBP에서 같은 이름으로 배치하고 UI 머터리얼을 Brush에 넣는다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BorderImage;

	/** BorderImage에 머터리얼이 없을 때 사용할 기본 UI 머터리얼. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "BorderImage에 머터리얼이 없을 때 사용할 기본 UI 머터리얼입니다."))
	TObjectPtr<UMaterialInterface> FallbackBorderMaterial;

	/** 머터리얼의 색상 파라미터 이름. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "머터리얼의 색상 파라미터 이름입니다."))
	FName ColorParameterName = TEXT("BoostColor");

	/** 머터리얼의 화면 덮임 양 파라미터 이름. 값이 클수록 테두리가 화면 안쪽으로 더 많이 들어옵니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "머터리얼의 화면 덮임 양 파라미터 이름입니다. 값이 클수록 테두리가 화면 안쪽으로 더 많이 들어옵니다."))
	FName CoverageParameterName = TEXT("Coverage");

	/** 머터리얼의 순간 펄스 파라미터 이름. 발동/갱신 순간에만 잠깐 올라갑니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "머터리얼의 순간 펄스 파라미터 이름입니다. 발동/갱신 순간에만 잠깐 올라갑니다."))
	FName PulseParameterName = TEXT("Pulse");

	/** 머터리얼의 전체 알파 파라미터 이름. 주 표현은 Coverage이며, 이 값은 사라질 때 정리용으로만 약하게 사용합니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "머터리얼의 전체 알파 파라미터 이름입니다. 주 표현은 Coverage이며, 이 값은 사라질 때 정리용으로만 약하게 사용합니다."))
	FName AlphaParameterName = TEXT("GlobalAlpha");

	/** 머터리얼의 강조 배율 파라미터 이름. 색 밝기나 왜곡 강도에 사용할 수 있습니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Material", meta = (ToolTip = "머터리얼의 강조 배율 파라미터 이름입니다. 색 밝기나 왜곡 강도에 사용할 수 있습니다."))
	FName IntensityParameterName = TEXT("Intensity");

	/** Intensity 1.0일 때 지속 중 화면 안쪽으로 들어오는 기본 덮임 양. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "Intensity 1.0일 때 지속 중 화면 안쪽으로 들어오는 기본 덮임 양입니다."))
	float CoverageAtIntensityOne = 0.16f;

	/** Intensity 1.0일 때 발동/갱신 순간 추가로 안쪽까지 번지는 덮임 양. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "Intensity 1.0일 때 발동/갱신 순간 추가로 안쪽까지 번지는 덮임 양입니다."))
	float PulseCoverageAtIntensityOne = 0.1f;

	/** 발동 펄스 지속 시간. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.01", ToolTip = "첫 발동 펄스 지속 시간입니다."))
	float ActivationPulseDuration = 0.26f;

	/** 갱신 펄스 지속 시간. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.01", ToolTip = "이미 켜진 Boost가 갱신될 때의 펄스 지속 시간입니다."))
	float RefreshPulseDuration = 0.18f;

	/** 갱신 펄스가 첫 발동 펄스보다 얼마나 강한지 조절한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.0", ToolTip = "갱신 펄스가 첫 발동 펄스보다 얼마나 강한지 조절합니다."))
	float RefreshPulseMultiplier = 0.75f;

	/** Coverage가 목표값으로 따라가는 속도. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.01", ToolTip = "Coverage가 목표값으로 따라가는 속도입니다."))
	float CoverageInterpSpeed = 12.f;

	/** Boost 종료 시 Coverage가 0으로 줄어드는 속도. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.01", ToolTip = "Boost 종료 시 Coverage가 0으로 줄어드는 속도입니다."))
	float StopInterpSpeed = 4.5f;

	/** Color가 새 Boost 색상으로 따라가는 속도. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.01", ToolTip = "Color가 새 Boost 색상으로 따라가는 속도입니다."))
	float ColorInterpSpeed = 18.f;

	/** Intensity 1.0 기준 지속 중 GlobalAlpha. Coverage가 주 표현이므로 너무 높게 잡지 않는 것을 권장한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boost Overlay|Animation", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "Intensity 1.0 기준 지속 중 GlobalAlpha입니다. Coverage가 주 표현이므로 너무 높게 잡지 않는 것을 권장합니다."))
	float SustainAlphaAtIntensityOne = 0.85f;

private:
	void InitializeDynamicMaterial();
	void ApplyMaterialParameters();
	float ComputePulseAlpha() const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BorderMID;

	FLinearColor CurrentColor = FLinearColor::White;
	FLinearColor TargetColor = FLinearColor::White;
	float CurrentCoverage = 0.f;
	float TargetCoverage = 0.f;
	float CurrentAlpha = 0.f;
	float TargetAlpha = 0.f;
	float CurrentIntensity = 0.f;
	float TargetIntensity = 0.f;
	float PulseElapsed = 0.f;
	float PulseDuration = 0.f;
	float PulsePeakCoverage = 0.f;
	bool bStopping = true;
	bool bFinishBroadcasted = false;
};
