#pragma once

#include "CoreMinimal.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "MA_LightningDodgeSkill.generated.h"

class UNiagaraSystem;
class UMaterialInterface;
class UDamageType;
struct FCollisionQueryParams;
struct FCollisionShape;

/**
 * 입력 방향으로 번개처럼 짧게 점멸 이동하는 Dodge 스킬.
 * 몽타주/루트모션을 사용하지 않고 중심 LineTrace와 도착 지점 캡슐 검사로 벽 앞에서 멈춘다.
 */
UCLASS(Blueprintable)
class MOCHIADVANTURE_API UMA_LightningDodgeSkill : public UMA_DodgeSkill
{
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) const override;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) override;

protected:
	/** SkillCooldown 효율이 1이고 MaxSpeed가 BaseStats 기준일 때 이동 거리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0.0"))
	float DistanceAtBaseSpeed = 700.f;

	/** 순간 이동 후 Dodge 상태/피해 면역을 유지할 짧은 시간. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0.0"))
	float ActiveDuration = 0.12f;

	/** 벽 충돌 시 Hit 지점보다 살짝 앞에서 멈추기 위한 여유 거리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0.0"))
	float WallStopOffset = 4.f;

	/** 중심 LineTrace로 계산한 목표 지점이 실제 캡슐과 겹칠 때 뒤로 물러나는 거리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0.0"))
	float SafeTargetBackstepDistance = 8.f;

	/** 안전한 목표 지점을 찾기 위해 뒤로 물러나며 검사할 최대 횟수. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0"))
	int32 SafeTargetBackstepAttempts = 8;

	/** 이 거리보다 적게 이동해야 한다면 Dodge를 시작하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning", meta = (ClampMin = "0.0"))
	float MinTravelDistance = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost")
	bool bSpawnStartGhost = true;

	/** 비워두면 GhostActor의 SuccessMaterial/GhostMaterial fallback을 사용한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost")
	TObjectPtr<UMaterialInterface> StartGhostMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StartGhostOpacity = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost", meta = (ClampMin = "0.0"))
	float StartGhostFadeInDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost", meta = (ClampMin = "0.0"))
	float StartGhostHoldDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost", meta = (ClampMin = "0.01"))
	float StartGhostFadeOutDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Ghost")
	FVector StartGhostMeshScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|VFX")
	TObjectPtr<UNiagaraSystem> StartVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|VFX")
	TObjectPtr<UNiagaraSystem> TrailVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|VFX")
	TObjectPtr<UNiagaraSystem> EndVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|VFX")
	FVector VFXScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Damage")
	bool bApplyArrivalDamage = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Damage", meta = (ClampMin = "0.0", EditCondition = "bApplyArrivalDamage", EditConditionHides))
	float ArrivalDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Damage", meta = (ClampMin = "0.0", EditCondition = "bApplyArrivalDamage", EditConditionHides))
	float ArrivalDamageRadius = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Damage", meta = (ClampMin = "0.0", EditCondition = "bApplyArrivalDamage", EditConditionHides))
	float ArrivalDamagePlayerDamageMultiplier = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Lightning|Damage", meta = (EditCondition = "bApplyArrivalDamage", EditConditionHides))
	TSubclassOf<UDamageType> ArrivalDamageTypeClass;

private:
	bool ResolveTargetLocation(AMA_CharacterBase* Character, FVector DodgeWorldDir, FVector& OutTargetLocation) const;
	bool ResolveSafeTargetLocation(AMA_CharacterBase* Character, const FVector& StartLocation, FVector DodgeWorldDir,
		const FVector& CandidateLocation, const FCollisionShape& CapsuleShape,
		const FCollisionQueryParams& QueryParams, FVector& OutTargetLocation) const;
	void ApplyTimedDodgeTags(AMA_CharacterBase* Character) const;
	void ApplyArrivalDamage(AMA_CharacterBase* Character, const FVector& Location) const;
	void SpawnStartGhost(AMA_CharacterBase* Character) const;
	void SpawnVFX(AMA_CharacterBase* Character, UNiagaraSystem* System, const FVector& Location,
		const FRotator& Rotation, const FVector& StartLocation, const FVector& EndLocation) const;
};
