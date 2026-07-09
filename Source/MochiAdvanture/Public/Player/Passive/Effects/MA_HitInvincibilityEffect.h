#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "MA_HitInvincibilityEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_HitInvincibilityEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UMA_HitInvincibilityEffect();

	/** 실제 피해를 받은 뒤 부여할 무적 지속 시간입니다. AddStack에서 누적됩니다. 0이면 Effect가 비활성화될 때까지 유지됩니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility", meta = (ClampMin = "0.0", ToolTip = "실제 피해를 받은 뒤 부여할 무적 지속 시간입니다. AddStack에서 누적됩니다. 0이면 Effect가 비활성화될 때까지 유지됩니다."))
	float InvincibilityDuration = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|VFX", meta = (ToolTip = "피격 후 무적이 활성화된 동안 캐릭터에 붙일 Niagara VFX입니다."))
	TObjectPtr<UNiagaraSystem> InvincibilityVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|VFX", meta = (ToolTip = "피격 후 무적 VFX를 캐릭터 기준으로 이동시킬 위치 오프셋입니다."))
	FVector InvincibilityVFXOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|VFX", meta = (ToolTip = "피격 후 무적 VFX의 기본 크기입니다. AddStack에서 누적됩니다."))
	FVector InvincibilityVFXScale = FVector::OneVector;

	/** 피격 후 무적이 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|Message", meta = (ToolTip = "피격 후 무적이 발동될 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText ActivatedMessage;

	/** ActivatedMessage 표시 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|Message", meta = (ToolTip = "피격 후 무적 메시지의 표시 색상입니다."))
	FLinearColor ActivatedMessageColor = FLinearColor::White;

	/** 피격 후 무적 상태에서 피해를 막았을 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|Message", meta = (ToolTip = "피격 후 무적 상태에서 피해를 막았을 때 표시할 메시지입니다. 비어 있으면 표시하지 않습니다."))
	FText BlockedMessage;

	/** BlockedMessage 표시 색상입니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Invincibility|Message", meta = (ToolTip = "피격 후 무적 차단 메시지의 표시 색상입니다."))
	FLinearColor BlockedMessageColor = FLinearColor::White;

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	static FGameplayTag GetInvincibilityTag();

	UFUNCTION()
	void OnCharacterTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                           AController* InstigatedBy, AActor* DamageCauser);

	UFUNCTION()
	void OnCharacterDamageBlocked(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                              const FGameplayTagContainer& BlockingTags, AController* InstigatedBy, AActor* DamageCauser);

	void ActivateInvincibility();
	void ExpireInvincibility();
	void ShowInvincibilityVFX();
	void HideInvincibilityVFX();

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveInvincibilityVFXComp;

	FTimerHandle InvincibilityTimerHandle;
	bool bInvincibilityActive = false;
};
