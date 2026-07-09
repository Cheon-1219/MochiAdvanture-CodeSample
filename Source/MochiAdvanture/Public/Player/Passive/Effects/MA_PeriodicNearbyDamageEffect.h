#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Utility/MA_IntervalTimerState.h"
#include "MA_PeriodicNearbyDamageEffect.generated.h"

class UDamageType;
class UCameraShakeBase;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;

/**
 * 일정 간격으로 플레이어 주변 적과 DamageableObject에 직접 피해를 주는 패시브 효과.
 * AddStack 시 Base 수치와 PlayerStat 수신 배율이 함께 누적된다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_PeriodicNearbyDamageEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Damage Type", meta = (ToolTip = "주기 피해에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ToolTip = "주기 피해의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 주기 피해 데미지에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ToolTip = "주기 피해 탐색 반경의 기본값입니다. 최종 반경 = BaseRadius + Final ProjectileScale * ProjectileScaleReceiveMultiplier. 값이 클수록 더 먼 적과 DamageableObject를 맞힙니다."))
	float BaseRadius = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 주기 피해 탐색 반경에 더하는 배율입니다. 최종 반경 = BaseRadius + Final ProjectileScale * 이 값."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ToolTip = "주기 피해 간격의 기본값입니다. 최종 간격 = BaseDamageInterval / (1 + Final AttackSpeed * AttackSpeedReceiveMultiplier). AddStack 시 값이 누적됩니다."))
	float BaseDamageInterval = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Stat Receive", meta = (ToolTip = "AttackSpeed 스탯으로 주기 피해 간격을 줄이는 배율입니다. 최종 간격 = BaseDamageInterval / (1 + Final AttackSpeed * 이 값). AddStack 시 값이 누적됩니다."))
	float AttackSpeedReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Targeting", meta = (ToolTip = "충전 완료 후 주변에 유효 대상이 들어왔는지 확인하는 주기입니다. 적이 없으면 충전 상태를 유지하다가 대상이 들어온 즉시 발동합니다."))
	float TargetSearchInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|VFX", meta = (ToolTip = "주기 피해가 발동할 때 플레이어 위치에 스폰할 Niagara VFX입니다. 비어 있으면 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> DamageVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|VFX", meta = (ToolTip = "주기 피해 VFX의 기본 크기입니다. BaseRadius일 때 이 크기로 표시되고, 최종 반경이 BaseRadius보다 커지거나 작아지는 비율만큼 자동 조정됩니다."))
	FVector DamageVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Camera Shake", meta = (ToolTip = "주기 피해가 발동할 때 재생할 Camera Shake 클래스입니다. 비어 있으면 카메라 쉐이크를 재생하지 않습니다."))
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Camera Shake", meta = (ToolTip = "주기 피해 Camera Shake 세기입니다. AddStack 시 누적됩니다."))
	float CameraShakeScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "주기 피해 범위에 남길 Decal Material입니다. AI Telegraph Decal Material처럼 Opacity scalar 파라미터를 가진 머티리얼을 사용합니다."))
	TObjectPtr<UMaterialInterface> DamageDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "Decal 투영 깊이입니다. AI Telegraph DecalThickness와 같은 의미입니다."))
	float DecalProjectionDepth = 256.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "Decal을 플레이어 위치보다 위로 띄울 Z 오프셋입니다."))
	float DecalZOffset = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "Decal이 처음 표시될 때의 Opacity 값입니다. AI Telegraph 기본값과 맞춰 0.1을 기본으로 둡니다."))
	float DecalInitialOpacity = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "Decal Opacity가 DecalInitialOpacity에서 0까지 Lerp되어 사라지는 시간입니다."))
	float DecalFadeDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Periodic Nearby Damage|Decal", meta = (ToolTip = "Decal Material에서 투명도를 제어할 scalar 파라미터 이름입니다. AI Telegraph Material은 Opacity를 사용합니다."))
	FName DecalOpacityParameterName = TEXT("Opacity");

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> CachedPlayerState;

	FTimerHandle ChargeTimerHandle;
	FTimerHandle TargetSearchTimerHandle;
	FMAIntervalTimerState ChargeIntervalTimerState;
	bool bIsCharged = false;

	void CompleteCharge();
	void TryTriggerChargedDamage();
	void ApplyChargedDamage(const TArray<AActor*>& Targets, FVector Origin, const FMAPlayerStatSet& Stats, float EffectiveRadius);
	TArray<AActor*> FindValidTargets(FVector Origin, float EffectiveRadius) const;
	void RefreshChargeTimer(bool bPreserveProgress);
	void StartTargetSearchTimer();
	void StopTargetSearchTimer();
	void HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats);
	FMAPlayerStatSet GetCurrentStats() const;
	float ComputeDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveDamageInterval(const FMAPlayerStatSet& Stats) const;
	FVector ComputeEffectiveVFXScale(float EffectiveRadius) const;
	void SpawnDamageDecal(FVector Location, float EffectiveRadius) const;
	void StartDamageDecalFade(UDecalComponent* DecalComp, UMaterialInstanceDynamic* DynamicMaterial) const;
};
