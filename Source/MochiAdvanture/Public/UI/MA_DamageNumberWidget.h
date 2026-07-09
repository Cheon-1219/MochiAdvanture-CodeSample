#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "MA_DamageNumberWidget.generated.h"

class UTextBlock;
class UDamageType;

USTRUCT(BlueprintType)
struct FMA_DamageNumberColorRule
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Color")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Color")
	FLinearColor TextColor = FLinearColor::White;
};

UCLASS()
class MOCHIADVANTURE_API UMA_DamageNumberWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetDamage(float Damage);
	void SetDamageScale(float Scale);
	void SetDamageType(TSubclassOf<UDamageType> DamageTypeClass);

	/** 스폰 시점의 월드 위치 저장 및 초기 속도 설정. SpawnDamageNumber에서 호출. */
	void SetSpawnWorldPos(FVector InWorldPos);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DamageText;

private:
	void CacheBaseDamageTextFont();
	void ApplyDamageFontSize();
	void ApplyDamageTextColor(TSubclassOf<UDamageType> DamageTypeClass);
	FLinearColor ResolveDamageTextColor(TSubclassOf<UDamageType> DamageTypeClass) const;
	void ApplyRenderScale(float ScaleMultiplier);
	void UpdateScreenPosition();

	FSlateFontInfo BaseDamageTextFont;
	FVector SpawnWorldPos = FVector::ZeroVector;
	FVector2D BaseScreenPos = FVector2D::ZeroVector;
	FVector2D ScreenOffset = FVector2D::ZeroVector;
	FVector2D ScreenVelocity = FVector2D::ZeroVector;
	float ElapsedTime = 0.f;
	float VisibleElapsedTime = 0.f;
	float DamageScale = 1.f;
	float AppearDelay = 0.f;
	float LifetimeRandomMultiplier = 1.f;
	bool bHasBaseDamageTextFont = false;

	/** Scale 1 기준 표시 시간. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float BaseLifetime = 0.55f;

	/** Scale 1에서 1 증가할 때 추가되는 표시 시간. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float LifetimePerScale = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MinAppearDelay = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MaxAppearDelay = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MinLifetimeRandomMultiplier = 0.9f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MaxLifetimeRandomMultiplier = 1.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Timing", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float FadeStartRatio = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Color", meta = (AllowPrivateAccess = "true"))
	FLinearColor DefaultTextColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Color", meta = (AllowPrivateAccess = "true"))
	TArray<FMA_DamageNumberColorRule> DamageTypeTextColors;

	/** 등장 시 적용되는 렌더 확대 배율. 데미지별 크기는 Font Size로 반영한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Scale", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float InitialScaleMultiplier = 1.35f;

	/** 사라질 때 적용되는 렌더 배율. 데미지별 크기는 Font Size로 반영한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Scale", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float FinalScaleMultiplier = 1.0f;

	/** 값이 클수록 초반에 더 빠르게 줄어든다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Scale", meta = (AllowPrivateAccess = "true", ClampMin = "0.01"))
	float ScaleShrinkEaseExponent = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Motion", meta = (AllowPrivateAccess = "true"))
	float ScreenGravity = 400.f; // px/s²

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Motion", meta = (AllowPrivateAccess = "true"))
	float MinInitialScreenVelocityX = -120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Motion", meta = (AllowPrivateAccess = "true"))
	float MaxInitialScreenVelocityX = 120.f;
};
