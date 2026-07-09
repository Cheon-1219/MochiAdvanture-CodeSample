#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MA_EffectBase.generated.h"

class AMA_CharacterBase;
class UNiagaraSystem;
class UNiagaraComponent;
class USceneComponent;

/**
 * ProjectileEffect와 PassiveEffect 공통 베이스.
 * VFX 생명주기(OnActivated/OnDeactivated)와 AddStack의 NiagaraScale 누적 로직을 제공한다.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew)
class MOCHIADVANTURE_API UMA_EffectBase : public UObject
{
	GENERATED_BODY()

protected:
	/** 효과 활성화 중 플레이어에게 부착해 루프 재생할 VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect|VFX")
	TObjectPtr<UNiagaraSystem> PassiveNiagaraEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect|VFX")
	bool bSpawnOnGround = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect|VFX")
	FVector NiagaraOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect|VFX")
	FVector NiagaraScale = FVector::OneVector;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveNiagaraComp;

	static constexpr float NiagaraDestroyDelaySeconds = 1.0f;

	static void ApplyScaleToNiagaraComponent(UNiagaraComponent* NiagaraComp, UNiagaraSystem* System, FVector Scale);
	void DeactivateAndDestroyNiagaraComponent(TObjectPtr<UNiagaraComponent>& NiagaraComp) const;

public:
	static UNiagaraComponent* SpawnScaleParameterizedSystemAtLocation(
		const UObject* WorldContextObject,
		UNiagaraSystem* System,
		FVector Location,
		FRotator Rotation,
		FVector Scale
	);

	UFUNCTION(BlueprintNativeEvent, Category = "Effect")
	void OnActivated(AMA_CharacterBase* Character);
	virtual void OnActivated_Implementation(AMA_CharacterBase* Character);

	UFUNCTION(BlueprintNativeEvent, Category = "Effect")
	void OnDeactivated(AMA_CharacterBase* Character);
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character);

	/**
	 * 같은 종류의 아이템을 추가로 획득했을 때 호출. Stack의 NiagaraScale을 자신에게 누적.
	 * 서브클래스에서 오버라이드해 추가 파라미터 누적 로직을 구현한다.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Effect")
	void AddStack(const UMA_EffectBase* Stack);
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack);
};
