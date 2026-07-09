#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MA_ComboComponent.generated.h"

class AMA_CharacterBase;
class AMA_PlayerStateBase;
class AController;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMAComboChanged, int32, ComboCount, float, StatScale);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MOCHIADVANTURE_API UMA_ComboComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMA_ComboComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintPure, Category = "Combo")
	int32 GetComboCount() const { return ComboCount; }

	UFUNCTION(BlueprintPure, Category = "Combo")
	float GetCurrentStatScale() const { return CurrentStatScale; }

	UFUNCTION(BlueprintPure, Category = "Combo")
	float GetRemainingResetTime() const;

	UFUNCTION(BlueprintPure, Category = "Combo")
	float GetCurrentResetDelay() const { return CurrentResetDelay; }

	UPROPERTY(BlueprintAssignable, Category = "Combo")
	FMAComboChanged OnComboChanged;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "1"))
	int32 MaxComboCount = 999;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Stats", meta = (ClampMin = "0"))
	int32 MaxStatComboCount = 100;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo|Stats", meta = (ClampMin = "0.0"))
	float StatScalePerCombo = 0.005f;

private:
	UFUNCTION()
	void HandleEnemyKilled();

	UFUNCTION()
	void HandleActualDamageTaken(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	void IncrementCombo();
	void ResetCombo();
	void RestartResetTimer();
	void ApplyComboStatScale();
	void BroadcastComboChanged();
	float ResolveComboResetDelay() const;
	AMA_CharacterBase* GetOwnerCharacter() const;
	AMA_PlayerStateBase* GetMAPlayerState() const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> Character;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> PlayerState;

	FTimerHandle ComboResetTimerHandle;
	int32 ComboCount = 0;
	float CurrentStatScale = 0.f;
	float CurrentResetDelay = 0.f;
};
