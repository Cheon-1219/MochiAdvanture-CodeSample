#pragma once

#include "CoreMinimal.h"
#include "Player/Passive/Effects/MA_PassiveEffect.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_HitNearbyDamageEffect.generated.h"

class UDamageType;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;

/**
 * 플레이어가 실제 피해를 받을 때 주변 적과 DamageableObject에 직접 피해를 주는 패시브 효과.
 * 무적/회피 등으로 막힌 피해에는 반응하지 않는다.
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API UMA_HitNearbyDamageEffect : public UMA_PassiveEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Damage Type", meta = (ToolTip = "피격 반격 피해에 사용할 DamageType입니다. 비어 있으면 기본 DamageType을 사용합니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Stat Receive", meta = (ToolTip = "피격 반격 피해의 기본값입니다. 최종 데미지 = BaseDamage + Final Damage * DamageReceiveMultiplier. DamageReceiveMultiplier가 0이어도 이 값만큼 데미지를 줍니다."))
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "Damage 스탯을 피격 반격 피해에 더하는 배율입니다. 최종 데미지 = BaseDamage + Final Damage * 이 값."))
	float DamageReceiveMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Stat Receive", meta = (ToolTip = "피격 반격 탐색 반경의 기본값입니다. 최종 반경 = BaseRadius + Final ProjectileScale * ProjectileScaleReceiveMultiplier."))
	float BaseRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Stat Receive", meta = (ClampMin = "0.0", ToolTip = "ProjectileScale 스탯을 피격 반격 탐색 반경에 더하는 배율입니다. 최종 반경 = BaseRadius + Final ProjectileScale * 이 값."))
	float ProjectileScaleReceiveMultiplier = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Projectile Effects", meta = (ToolTip = "피격 반격 피해가 Projectile Effect를 추가로 발동할지 여부입니다."))
	bool bCanTriggerProjectileEffects = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|VFX", meta = (ToolTip = "피격 반격이 발동할 때 플레이어 위치에 스폰할 Niagara VFX입니다. 비어 있으면 연출을 표시하지 않습니다."))
	TObjectPtr<UNiagaraSystem> DamageVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|VFX", meta = (ToolTip = "피격 반격 VFX의 기본 크기입니다."))
	FVector DamageVFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "피격 반격 범위에 남길 Decal Material입니다. AI Telegraph Decal Material처럼 Opacity scalar 파라미터를 가진 머티리얼을 사용합니다."))
	TObjectPtr<UMaterialInterface> DamageDecalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "Decal 투영 깊이입니다. AI Telegraph DecalThickness와 같은 의미입니다."))
	float DecalProjectionDepth = 256.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "Decal을 플레이어 위치보다 위로 띄울 Z 오프셋입니다."))
	float DecalZOffset = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "Decal이 처음 표시될 때의 Opacity 값입니다. AI Telegraph 기본값과 맞춰 0.1을 기본으로 둡니다."))
	float DecalInitialOpacity = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "Decal Opacity가 DecalInitialOpacity에서 0까지 Lerp되어 사라지는 시간입니다."))
	float DecalFadeDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Nearby Damage|Decal", meta = (ToolTip = "Decal Material에서 투명도를 제어할 scalar 파라미터 이름입니다. AI Telegraph Material은 Opacity를 사용합니다."))
	FName DecalOpacityParameterName = TEXT("Opacity");

	virtual void OnActivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void OnDeactivated_Implementation(AMA_CharacterBase* Character) override;
	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;
	virtual bool NeedsTick() const override { return false; }

private:
	UFUNCTION()
	void OnCharacterTakeDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                           AController* InstigatedBy, AActor* DamageCauser);

	void ApplyNearbyDamage(FVector Origin);
	TArray<AActor*> FindValidTargets(FVector Origin, float EffectiveRadius) const;
	FMAPlayerStatSet GetCurrentStats() const;
	float ComputeDamage(const FMAPlayerStatSet& Stats) const;
	float ComputeEffectiveRadius(const FMAPlayerStatSet& Stats) const;
	void SpawnDamageDecal(FVector Location, float EffectiveRadius) const;
	void StartDamageDecalFade(UDecalComponent* DecalComp, UMaterialInstanceDynamic* DynamicMaterial) const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> CachedCharacter;

	UPROPERTY()
	TObjectPtr<AMA_PlayerStateBase> CachedPlayerState;
};
