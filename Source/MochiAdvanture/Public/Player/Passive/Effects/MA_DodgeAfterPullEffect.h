#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_DodgeAfterPullEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class AMA_AICharacterBase;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_DodgeAfterPullEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ClampMin = "0.0", ToolTip = "회피 입력 후 끌어당김이 시작되기까지의 지연 시간입니다."))
	float Delay = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull|Stat Receive", meta = (ToolTip = "회피 후 끌어당김 반경의 기본값입니다. 최종 반경 = BaseRadius + Final Range * RangeReceiveMultiplier. 값이 클수록 더 멀리 있는 적도 끌어당깁니다."))
	float BaseRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Range 스탯을 회피 후 끌어당김 반경에 더하는 배율입니다. 최종 반경 = BaseRadius + Final Range * 이 값. Range가 높을수록 더 멀리 있는 적도 끌어당깁니다."))
	float RangeReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "적을 중심 위치로 끌어당기는 지속 시간입니다."))
	float PullDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ClampMin = "0.0", ToolTip = "끌어당김에 적용할 최소 이동 속도입니다."))
	float MinPullSpeed = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ClampMin = "0.0", ToolTip = "끌어당김에 적용할 최대 이동 속도입니다."))
	float MaxPullSpeed = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "끌어당김 중 추가로 적용할 위쪽 방향 속도입니다."))
	float PullUpwardStrength = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "켜면 대상의 기존 XY 속도를 끌어당김 속도로 덮어씁니다."))
	bool bOverrideXYVelocity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "켜면 대상의 기존 Z 속도를 끌어당김 속도로 덮어씁니다."))
	bool bOverrideZVelocity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "끌어당김 전 위치에 미리 표시할 Niagara VFX입니다. 비어 있으면 사전 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> PrePullVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "끌어당김 전 VFX의 기본 크기입니다."))
	FVector PrePullVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "끌어당김이 시작될 때 표시할 Niagara VFX입니다. 비어 있으면 끌어당김 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> PullVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DodgeAfterPull", meta = (ToolTip = "끌어당김 VFX의 기본 크기입니다."))
	FVector PullVFXScale = FVector(1.f);

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual void OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character) override;
	virtual bool NeedsTick() const override { return true; }

private:
	struct FActivePullState
	{
		FVector Center = FVector::ZeroVector;
		float ElapsedTime = 0.f;
		TArray<TWeakObjectPtr<AMA_AICharacterBase>> Targets;
	};

	UFUNCTION()
	void OnDodgeStarted();

	void PullEnemies(int32 PullId, FVector Location);
	void UpdateActivePulls(float DeltaTime);
	void ApplyPullToTarget(AMA_AICharacterBase* AICharacter, const FVector& Center) const;
	float ComputeEffectiveRadius() const;
	UNiagaraComponent* SpawnPrePullVFX(FVector Location) const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TMap<int32, TObjectPtr<UNiagaraComponent>> PendingPrePullVFX;

	TMap<int32, FTimerHandle> PendingTimers;
	TMap<int32, FActivePullState> ActivePulls;
	int32 NextPullId = 1;
};
