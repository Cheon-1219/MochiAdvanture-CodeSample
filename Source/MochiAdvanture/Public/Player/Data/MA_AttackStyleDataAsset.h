#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "GameplayTagContainer.h"
#include "NiagaraSystem.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Engine/DataAsset.h"
#include "Sound/SoundBase.h"
#include "MA_AttackStyleDataAsset.generated.h"

/** 차지 공격 전용 설정. FMAAttackStyleEntry와 FMAResolvedAttackStyle에서 공유. */
USTRUCT(BlueprintType)
struct FMAChargeSettings
{
	GENERATED_BODY()

	/** 설정되면 차지 시작마다 null이 아닌 항목 중 하나를 랜덤 선택. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	TArray<TObjectPtr<UAnimMontage>> ChargeMontages;

	/** 이 시간 이전에 릴리즈하면 최소 충전 후 발사 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinChargeTime = 0.3f;

	/** AttackSpeed = 1일 때 풀차지까지 걸리는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxChargeTimeAtBaseSpeed = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinDamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxDamageMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinProjectileSpeedMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxProjectileSpeedMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinRangeMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxRangeMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MinScaleMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	float MaxScaleMultiplier = 2.f;

	/** null이면 선형 보간. X축 [0,1] = ChargeRatio, Y축 [0,1] = 실제 적용 비율. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	TObjectPtr<UCurveFloat> ChargeCurve = nullptr;

	/** 차지 중 유지되는 Niagara 이펙트. 진행률에 따라 Scale이 커지고 차지 종료 시 제거된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	TObjectPtr<UNiagaraSystem> ChargeVFX = nullptr;

	/** 설정하면 ChargeVFX를 캐릭터 Mesh의 해당 소켓에 부착. 비워두면 캐릭터 Root에 부착. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	FName ChargeVFXSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge", meta = (ClampMin = "0.0"))
	float ChargeVFXMinScale = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge", meta = (ClampMin = "0.0"))
	float ChargeVFXMaxScale = 1.f;

	/** 풀차지 발사 시 한 번 재생될 Niagara 이펙트. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	TObjectPtr<UNiagaraSystem> FullChargeVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	TArray<TObjectPtr<USoundBase>> FullChargeSFX;

	/** 설정하면 풀차지 VFX를 캐릭터 Mesh의 해당 소켓 위치에서 재생. 비워두면 캐릭터 위치를 사용. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Charge")
	FName FullChargeVFXSocketName = NAME_None;

};

USTRUCT(BlueprintType)
struct FMAAttackStyleEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	int32 Priority = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	FGameplayTagContainer RequiredTags;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TArray<TObjectPtr<UAnimMontage>> AttackMontages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	/** true면 마우스 커서 방향으로 조준 (최대 45도 클램프). Arc/SkyLaser 계열에 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	bool bUseMouseTargeting = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	bool bUseAimAssist = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Attack")
	float TotalDamageModifier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge")
	bool bIsChargeAttack = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (EditCondition = "bIsChargeAttack", EditConditionHides))
	FMAChargeSettings ChargeSettings;
};

UCLASS()
class MOCHIADVANTURE_API UMA_AttackStyleDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack", meta = (TitleProperty = "RequiredTags"))
	TArray<FMAAttackStyleEntry> Entries;
};
