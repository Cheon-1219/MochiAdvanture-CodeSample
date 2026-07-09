#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Player/Effects/MA_EffectCascade.h"
#include "Player/Effects/MA_EffectBase.h"
#include "MA_ProjectileEffect.generated.h"

class AMA_ProjectileBase;

USTRUCT(BlueprintType)
struct FMAEffectVFXDamageScaleSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Scale", meta = (ClampMin = "0.0", ToolTip = "VFX 크기 보정에 사용할 최소 데미지 기준값입니다. 이 값 이하의 데미지는 최소 크기 배율을 사용합니다."))
	float MinDamage = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Scale", meta = (ClampMin = "0.0", ToolTip = "VFX 크기 보정에 사용할 최대 데미지 기준값입니다. 이 값 이상의 데미지는 최대 크기 배율을 사용합니다."))
	float MaxDamage = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Scale", meta = (ClampMin = "0.0", ToolTip = "최소 데미지 기준에서 적용할 VFX 크기 배율입니다."))
	float MinScaleMultiplier = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Scale", meta = (ClampMin = "0.0", ToolTip = "최대 데미지 기준에서 적용할 VFX 크기 배율입니다."))
	float MaxScaleMultiplier = 2.0f;
};

/** 투사체 피격·소멸 이벤트 시 Effect에 전달되는 투사체 정보. */
USTRUCT(BlueprintType)
struct FMAProjectileEventInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	float Damage = 0.f;

	UPROPERTY(BlueprintReadWrite)
	int32 Pierce = 0;

	UPROPERTY(BlueprintReadWrite)
	float Range = 0.f;

	UPROPERTY(BlueprintReadWrite)
	float Scale = 1.f;

	UPROPERTY(BlueprintReadWrite)
	float ProjectileSpeed = 0.f;
};

/**
 * 투사체 피격 시 실행되는 효과의 베이스 클래스.
 * 아이템 장착 시 CombatComponent에서 인스턴스를 생성하고, 투사체는 레퍼런스만 보유한다.
 * 새 효과 추가 시 이 클래스를 상속하고 OnProjectileHit을 구현한다.
 *
 * EditInlineNew: 아이템의 EffectModifier 프로퍼티에서 에디터 인라인 편집을 허용.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew)
class MOCHIADVANTURE_API UMA_ProjectileEffect : public UMA_EffectBase
{
	GENERATED_BODY()

public:
	static float ComputeDamageVFXScaleMultiplier(float Damage, const FMAEffectVFXDamageScaleSettings& Settings);
	static FVector ApplyDamageVFXScale(FVector BaseScale, float Damage, const FMAEffectVFXDamageScaleSettings& Settings);

	void SetSourceEffectTag(FGameplayTag InTag) { SourceEffectTag = InTag; }
	FGameplayTag GetSourceEffectTag() const { return SourceEffectTag; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Rules", meta = (ToolTip = "켜면 플레이어가 직접 발사한 원본 투사체에서만 이 Effect가 발동합니다."))
	bool bRequirePlayerDirectProjectile = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Rules", meta = (ToolTip = "켜면 이 Effect가 만든 데미지나 투사체가 다른 Projectile Effect를 다시 발동할 수 있습니다."))
	bool bCanTriggerOtherEffects = false;

	/** 원본 Info에 유효한 Pierce가 없을 때 사용할 기본 관통값. OrbitSphere 등 비투사체 소스용 fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Fallback", meta = (ClampMin = "1", ToolTip = "원본 Info에 유효한 Pierce가 없을 때 사용할 기본 관통값입니다. OrbitSphere 같은 비투사체 소스용 fallback입니다."))
	int32 FallbackPierce = 1;

	/** 원본 Info에 유효한 Range가 없을 때 사용할 기본 사거리. OrbitSphere 등 비투사체 소스용 fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Fallback", meta = (ClampMin = "0.0", ToolTip = "원본 Info에 유효한 Range가 없을 때 사용할 기본 사거리입니다. OrbitSphere 같은 비투사체 소스용 fallback입니다."))
	float FallbackRange = 800.f;

	/** 원본 Info에 유효한 Scale이 없을 때 사용할 기본 크기. OrbitSphere 등 비투사체 소스용 fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Fallback", meta = (ClampMin = "0.0", ToolTip = "원본 Info에 유효한 Scale이 없을 때 사용할 기본 크기입니다. OrbitSphere 같은 비투사체 소스용 fallback입니다."))
	float FallbackScale = 1.0f;

	/** 원본 Info에 유효한 ProjectileSpeed가 없을 때 사용할 기본 속도. OrbitSphere 등 비투사체 소스용 fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ProjectileEffect|Fallback", meta = (ClampMin = "0.0", ToolTip = "원본 Info에 유효한 ProjectileSpeed가 없을 때 사용할 기본 속도입니다. OrbitSphere 같은 비투사체 소스용 fallback입니다."))
	float FallbackProjectileSpeed = 1200.f;

	/**
	 * 투사체가 적에 명중했을 때 호출.
	 * @param HitActor   직접 피격된 액터
	 * @param Projectile 이벤트를 발생시킨 투사체 (Owner·Instigator·World 접근에 사용)
	 * @param Location   피격 위치 (폭발·체인 등의 중심점으로 사용)
	 * @param Info       투사체 수치 정보 (Damage, Pierce, Range, Scale, ProjectileSpeed)
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "ProjectileEffect")
	void OnProjectileHit(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info);
	virtual void OnProjectileHit_Implementation(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info) {}

	virtual void OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context);
	virtual void OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source);
	bool CanTriggerFromContext(const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source) const;
	bool CanTriggerOtherEffects() const { return bCanTriggerOtherEffects; }

	/**
	 * 투사체가 소멸할 때 호출 (관통 소진, 사거리 초과, 룸 전환 등).
	 * @param Projectile 소멸하는 투사체
	 * @param Location   소멸 위치
	 * @param Info       투사체 수치 정보
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "ProjectileEffect")
	void OnProjectileDestroy(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info);
	virtual void OnProjectileDestroy_Implementation(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info) {}

	virtual void OnProjectileDestroyWithContext(AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context);

	/**
	 * 투사체 Tick마다 호출. bDestroyPending 상태에서는 ProjectileBase가 호출하지 않음.
	 * @param Projectile 이벤트를 발생시킨 투사체
	 * @param Info       투사체 수치 정보
	 * @param DeltaTime  프레임 델타 타임
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "ProjectileEffect")
	void OnProjectileTick(AMA_ProjectileBase* Projectile, const FMAProjectileEventInfo& Info, float DeltaTime);
	virtual void OnProjectileTick_Implementation(AMA_ProjectileBase* Projectile, const FMAProjectileEventInfo& Info, float DeltaTime) {}

	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "ProjectileEffect")
	bool NeedsProjectileTick() const;
	virtual bool NeedsProjectileTick_Implementation() const { return false; }

	virtual void AddStack_Implementation(const UMA_EffectBase* Stack) override;

private:
	UPROPERTY(Transient)
	FGameplayTag SourceEffectTag;
};
