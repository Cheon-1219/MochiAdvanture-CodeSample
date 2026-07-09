#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_BonusProjectileEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UDamageType;

/**
 * 매 N번째 기본 공격 발사 후 추가 투사체를 발사하는 패시브 효과.
 * 기본 공격의 Params는 변경하지 않고, 완료 후 별도 투사체만 스폰한다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_BonusProjectileEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile", meta = (ToolTip = "추가 투사체가 발동되는 공격 간격입니다. 4이면 4번째, 8번째, 12번째 실제 발사 공격마다 발동합니다. AddStack에서 누적됩니다."))
	int32 AttackInterval = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile", meta = (ToolTip = "추가 발사에 사용할 투사체 클래스입니다. 비어 있으면 현재 기본 공격 투사체 클래스를 사용합니다."))
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile", meta = (ToolTip = "추가 투사체의 직접 피해에 사용할 DamageType입니다. 비어 있으면 원본 투사체 DamageType을 유지합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 데미지의 기본값입니다. 최종 데미지 = BaseDamage + Source Damage * DamageReceiveMultiplier."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Damage를 추가 투사체 데미지에 더하는 배율입니다."))
	float DamageReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 관통 수의 기본값입니다. 최종 관통 = BasePierce + RoundToInt(Source Pierce * PierceReceiveMultiplier)."))
	int32 BasePierce = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Pierce를 추가 투사체 관통 수에 더하는 배율입니다."))
	float PierceReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 사거리의 기본값입니다. 최종 사거리 = BaseRange + Source Range * RangeReceiveMultiplier."))
	float BaseRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source Range를 추가 투사체 사거리에 더하는 배율입니다."))
	float RangeReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 크기의 기본값입니다. 최종 크기 = BaseScale + Source ProjectileScale * ProjectileScaleReceiveMultiplier."))
	float BaseScale = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source ProjectileScale을 추가 투사체 크기에 더하는 배율입니다."))
	float ProjectileScaleReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 속도의 기본값입니다. 최종 속도 = BaseProjectileSpeed + Source ProjectileSpeed * ProjectileSpeedReceiveMultiplier."))
	float BaseProjectileSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source ProjectileSpeed를 추가 투사체 속도에 더하는 배율입니다."))
	float ProjectileSpeedReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0", ToolTip = "추가 투사체 발사 수의 기본값입니다. 최종 발사 수 = BaseProjectileCount + RoundToInt(Source ProjectileCount * ProjectileCountReceiveMultiplier)."))
	int32 BaseProjectileCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source ProjectileCount를 추가 투사체 발사 수에 더하는 배율입니다."))
	float ProjectileCountReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ToolTip = "추가 투사체 분산각의 기본값입니다. 최종 분산각 = BaseSpreadAngle + Source SpreadAngle * SpreadAngleReceiveMultiplier."))
	float BaseSpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Source SpreadAngle을 추가 투사체 분산각에 더하는 배율입니다."))
	float SpreadAngleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile", meta = (ToolTip = "true면 추가 투사체에 현재 활성 ProjectileEffect 목록을 싣습니다."))
	bool bCanTriggerProjectileEffects = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile", meta = (ToolTip = "true면 추가 투사체를 PlayerDirect 출처로 표시합니다. SplitEffect처럼 직접 발사체만 요구하는 ProjectileEffect까지 발동시킬 때 사용합니다."))
	bool bTreatAsPlayerDirectProjectile = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Ready", meta = (ToolTip = "다음 공격에서 보너스 투사체가 발동될 때 캐릭터에 붙여 표시할 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> ReadyVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Ready", meta = (ToolTip = "보너스 투사체 준비 VFX를 캐릭터 기준으로 이동시킬 위치 오프셋입니다."))
	FVector ReadyVFXOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Ready", meta = (ToolTip = "보너스 투사체 준비 VFX의 기본 크기입니다."))
	FVector ReadyVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Message", meta = (ToolTip = "다음 공격에서 보너스 투사체가 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BoostActivatedMessage = FText::FromString(TEXT("Bonus Projectile Ready"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|Message", meta = (ToolTip = "보너스 투사체 준비 메시지의 표시 색상입니다."))
	FLinearColor BoostActivatedMessageColor = FLinearColor(0.35f, 0.75f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BonusProjectile|HUD", meta = (ToolTip = "보너스 투사체 준비/소모 시 화면 테두리에 표시할 HUD 연출 설정입니다."))
	FMA_BoostOverlaySettings BoostOverlaySettings;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void OnProjectileFireCompleted(const FMAAdditionalProjectileFireContext& Context) override;

private:
	void ShowReadyVFX();
	void HideReadyVFX();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveReadyVFXComp;

	int32 AttackCount = 0;

	float ComputeDamage(const FMAProjectileInitParams& SourceParams) const;
	int32 ComputePierce(const FMAProjectileInitParams& SourceParams) const;
	float ComputeRange(const FMAProjectileInitParams& SourceParams) const;
	float ComputeScale(const FMAProjectileInitParams& SourceParams) const;
	float ComputeProjectileSpeed(const FMAProjectileInitParams& SourceParams) const;
	int32 ComputeProjectileCount(const FMAAdditionalProjectileFireContext& Context) const;
	float ComputeSpreadAngle(const FMAAdditionalProjectileFireContext& Context) const;
};
