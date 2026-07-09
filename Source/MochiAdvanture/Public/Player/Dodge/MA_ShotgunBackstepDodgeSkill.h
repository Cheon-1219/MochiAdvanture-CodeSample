#pragma once

#include "CoreMinimal.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "MA_ShotgunBackstepDodgeSkill.generated.h"

class UAnimMontage;
class AMA_ProjectileBase;

/**
 * 마우스 조준 방향의 반대로 캐릭터를 밀어내는 Dodge 스킬.
 * 루트모션이 없는 스킬용 기본 구현이며 이동 거리는 MaxSpeed 비율로 스케일된다.
 */
UCLASS(Blueprintable)
class MOCHIADVANTURE_API UMA_ShotgunBackstepDodgeSkill : public UMA_DodgeSkill
{
	GENERATED_BODY()

public:
	virtual bool Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
		const FMADodgeInputContext& InputContext) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float BackstepDistanceAtBaseSpeed = 600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge", meta = (ClampMin = "0.01"))
	float BackstepDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	FName MuzzleSocketName = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile", meta = (ClampMin = "1"))
	int32 ProjectileCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile", meta = (ClampMin = "0.0"))
	float SpreadAngle = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	float DamageMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	float ProjectileSpeedMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	float RangeMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	float ProjectileScaleMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	int32 PierceAdd = 99;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge|Projectile")
	bool bIncludeProjectileEffects = false;

private:
	FVector ResolveBackstepDirection(const AMA_CharacterBase* Character, const FMADodgeInputContext& InputContext) const;
	void FireShotgunProjectile(AMA_CharacterBase* Character, const FMADodgeInputContext& InputContext) const;
};
