#pragma once

#include "CoreMinimal.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "MA_ActiveSkill_DashSlash.generated.h"

class UDamageType;
class AActor;
class UAnimMontage;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * 전방으로 순간 돌진하고 지나간 경로의 적/피해 가능 오브젝트에 피해를 주는 ActiveSkill.
 * PlayerCharacter 채널 기준 중심 LineTrace로 전진 충돌 앞에서 멈추되, EnemyCharacter는 이동을 막지 않는다.
 */
UCLASS(Blueprintable)
class MOCHIADVANTURE_API UMA_ActiveSkill_DashSlash : public UMA_ActiveSkill
{
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMA_CharacterBase* Character, const UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) const override;

	virtual bool Activate(AMA_CharacterBase* Character, UMA_ActiveSkillComponent* ActiveSkillComponent,
		int32 SlotIndex, const FMAActiveSkillInputContext& InputContext) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ClampMin = "0.0", ToolTip = "스킬 사용 시 이동할 기본 거리(cm)입니다. PlayerCharacter 채널 중심 LineTrace에서 막히는 장애물이 있으면 이 거리보다 짧게 이동할 수 있습니다."))
	float DashDistance = 650.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ToolTip = "켜면 현재 이동 입력 방향으로 돌진하고, 이동 입력이 없으면 마우스 조준 위치로 돌진합니다. 끄면 항상 마우스 조준 위치로 돌진합니다."))
	bool bUseMoveInputDirection = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ClampMin = "0.0", ToolTip = "전진 충돌 시 Hit 지점보다 앞에서 멈추기 위한 여유 거리(cm)입니다."))
	float WallStopOffset = 4.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ClampMin = "0.0", ToolTip = "계산된 이동 거리가 이 값보다 짧으면 스킬 사용을 실패 처리합니다."))
	float MinTravelDistance = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ClampMin = "0.0", ToolTip = "0보다 크면 이 시간 동안 시작점에서 도착점까지 빠르게 보간 이동합니다. Mesh에 부착된 Trail VFX가 여러 프레임의 이동을 샘플링할 수 있게 합니다."))
	float DashTravelDuration = 0.08f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash",
		meta = (ClampMin = "0.001", ToolTip = "DashTravelDuration 동안 위치를 갱신할 간격입니다. 작을수록 Trail 샘플이 촘촘하지만 타이머 호출이 늘어납니다."))
	float DashTravelUpdateInterval = 0.005f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Montage",
		meta = (ToolTip = "스킬 사용 시 재생할 몽타주 목록입니다. 비어 있으면 몽타주 없이 기존 DashSlash 흐름을 사용합니다."))
	TArray<TObjectPtr<UAnimMontage>> DashSlashMontages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Montage",
		meta = (ClampMin = "0.0", ToolTip = "현재 공격 속도에 추가로 곱할 몽타주 재생 속도 배율입니다. 1이면 공격 속도만 반영합니다."))
	float MontagePlayRateMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ToolTip = "켜면 Dash 시작 지점에 현재 메시 포즈의 Ghost 잔상을 스폰합니다."))
	bool bSpawnStartGhost = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ToolTip = "Dash 시작 Ghost에 사용할 머터리얼입니다. 연두색 연출이 필요하면 해당 색의 Ghost 머터리얼을 지정합니다."))
	TObjectPtr<UMaterialInterface> StartGhostMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "Dash 시작 Ghost의 초기 불투명도입니다."))
	float StartGhostOpacity = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ClampMin = "0.0", ToolTip = "Dash 시작 Ghost의 페이드인 시간입니다."))
	float StartGhostFadeInDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ClampMin = "0.0", ToolTip = "Dash 시작 Ghost가 최대 불투명도로 유지되는 시간입니다."))
	float StartGhostHoldDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ClampMin = "0.01", ToolTip = "Dash 시작 Ghost의 페이드아웃 시간입니다."))
	float StartGhostFadeOutDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Ghost",
		meta = (ToolTip = "Dash 시작 Ghost 메시 스케일 배율입니다."))
	FVector StartGhostMeshScale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Damage",
		meta = (ClampMin = "0.0", ToolTip = "지나간 경로에 있는 대상에게 주는 기본 피해량입니다."))
	float Damage = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Damage",
		meta = (ClampMin = "0.0", ToolTip = "플레이어 최종 Damage 스탯에 곱해 추가할 피해 배율입니다. 예: 1이면 최종 Damage만큼 추가 피해를 줍니다."))
	float DamagePlayerDamageMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Damage",
		meta = (ClampMin = "0.0", ToolTip = "돌진 경로 주변을 판정할 반경(cm)입니다. 이 반경 안의 적과 피해 가능 오브젝트가 피해 대상 후보가 됩니다."))
	float DamageRadius = 120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Damage",
		meta = (ToolTip = "피해에 사용할 DamageType입니다. 비워두면 기본 UDamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Cooldown",
		meta = (ClampMin = "0.0", ToolTip = "DashSlash가 피해를 준 대상이 이 시간 안에 사망하면 DashSlash 쿨타임을 초기화합니다. 0이면 ApplyPointDamage 직후 사망한 경우만 처리합니다."))
	float CooldownResetGraceDuration = 0.05f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Cooldown",
		meta = (ToolTip = "DashSlash 처치로 쿨타임이 초기화될 때 즉시 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText CooldownResetMessage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|Cooldown",
		meta = (ToolTip = "DashSlash 쿨타임 초기화 메시지 색상입니다."))
	FLinearColor CooldownResetMessageColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ToolTip = "돌진 시작 위치에 재생할 나이아가라 이펙트입니다."))
	TObjectPtr<UNiagaraSystem> StartVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ToolTip = "돌진 경로 중앙에 재생할 나이아가라 이펙트입니다. StartLocation, EndLocation, DashDirection, Distance 파라미터를 전달합니다."))
	TObjectPtr<UNiagaraSystem> TrailVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ToolTip = "켜면 TrailVFX를 월드 중간 지점에 스폰하지 않고 캐릭터 Mesh에 붙인 뒤 보간 이동 중 재생합니다."))
	bool bAttachTrailVFXToMesh = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ClampMin = "0.0", ToolTip = "보간 이동 완료 후 Mesh에 붙인 TrailVFX를 끄기 전까지 기다리는 시간입니다."))
	float TrailVFXDeactivateDelay = 0.05f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ToolTip = "돌진 도착 위치에 재생할 나이아가라 이펙트입니다."))
	TObjectPtr<UNiagaraSystem> EndVFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ActiveSkill|DashSlash|VFX",
		meta = (ToolTip = "Start/Trail/End VFX에 공통으로 곱할 스케일입니다."))
	FVector VFXScale = FVector::OneVector;

private:
	bool ResolveDashDirection(const AMA_CharacterBase* Character, const FMAActiveSkillInputContext& InputContext,
		FVector& OutDashDirection) const;
	bool ResolveTargetLocation(AMA_CharacterBase* Character, const FVector& DashDirection,
		FVector& OutTargetLocation) const;
	bool PlayDashSlashMontage(AMA_CharacterBase* Character) const;
	UAnimMontage* SelectDashSlashMontage() const;
	float ResolveMontagePlayRate(const AMA_CharacterBase* Character) const;
	void FaceDashDirection(AMA_CharacterBase* Character, const FVector& DashDirection) const;
	void SpawnStartGhost(AMA_CharacterBase* Character) const;
	void MoveCharacterAlongDash(AMA_CharacterBase* Character, const FVector& StartLocation,
		const FVector& TargetLocation, const FVector& DashDirection, UNiagaraComponent* AttachedTrailVFX,
		UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex, float DamageMultiplier) const;
	void ApplyPathDamage(AMA_CharacterBase* Character, const FVector& StartLocation, const FVector& EndLocation,
		const FVector& DashDirection, UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex,
		float DamageMultiplier) const;
	void CheckCooldownResetFromDamagedTargets(UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex,
		const TArray<TWeakObjectPtr<AActor>>& DamagedTargets) const;
	void QueueCooldownReset(UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex) const;
	void ShowCooldownResetMessage(UMA_ActiveSkillComponent* ActiveSkillComponent) const;
	bool HasDeadDashTarget(const TArray<TWeakObjectPtr<AActor>>& DamagedTargets) const;
	UNiagaraComponent* SpawnAttachedTrailVFX(AMA_CharacterBase* Character, const FRotator& Rotation,
		const FVector& StartLocation, const FVector& EndLocation) const;
	void DeactivateAttachedTrailVFX(AMA_CharacterBase* Character, UNiagaraComponent* TrailComponent) const;
	void SpawnVFX(AMA_CharacterBase* Character, UNiagaraSystem* System, const FVector& Location,
		const FRotator& Rotation, const FVector& StartLocation, const FVector& EndLocation) const;
};
