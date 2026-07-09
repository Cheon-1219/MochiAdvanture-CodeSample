#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_OrbitSphereActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraSystem;
class AMA_CharacterBase;
class UDamageType;

/**
 * 플레이어 주위를 공전하는 구체 액터.
 * OrbitSphereEffect에서 스폰·위치 갱신을 담당하며, 이 클래스는 충돌 감지와 데미지 적용만 처리한다.
 *
 * 에디터 설정:
 *   SphereMesh - 표시할 StaticMesh (기본값: 엔진 Sphere)
 */
UCLASS(BlueprintType, Blueprintable)
class MOCHIADVANTURE_API AMA_OrbitSphereActor : public AActor
{
	GENERATED_BODY()

public:
	AMA_OrbitSphereActor();

	/**
	 * 스폰 직후 Effect에서 호출. 오너 캐릭터, 적용 데미지, 히트 쿨다운, 크기 배율을 설정한다.
	 * HitCooldown은 Effect에서 OrbitSpeed에 따라 계산해서 전달한다.
	 */
	void Initialize(AMA_CharacterBase* InOwnerCharacter, float InDamage, float InHitCooldown, float InSphereScale, bool bInCanTriggerProjectileEffects, TSubclassOf<UDamageType> InDamageTypeClass);

	/** Owner의 스탯 변경 시 Effect가 계산한 최종 데미지를 갱신한다. */
	void SetDamage(float InDamage);

	/** Owner의 스탯 변경 시 기존 구체를 유지한 채 전투 수치만 갱신한다. */
	void UpdateStats(float InDamage, float InHitCooldown, float InSphereScale, bool bInCanTriggerProjectileEffects, TSubclassOf<UDamageType> InDamageTypeClass);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> SphereCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SphereMesh;

	/** 적에게 닿았을 때 피격 위치에 재생할 Niagara VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TObjectPtr<UNiagaraSystem> HitVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FVector HitVFXScale = FVector::OneVector;

private:
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                    bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	float Damage = 1.f;
	float HitCooldown = 0.5f;
	bool bCanTriggerProjectileEffects = true;
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 타겟별 마지막 피격 월드 시간. 쿨다운 체크에 사용. */
	UPROPERTY()
	TMap<AActor*, float> HitCooldownMap;
};
