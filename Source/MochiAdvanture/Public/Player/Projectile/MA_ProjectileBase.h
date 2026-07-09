#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interface/MA_RoomClearCleanupInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"
#include "Utility/MA_DamageTargetPolicy.h"
#include "MA_ProjectileBase.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UDamageType;
class USoundBase;
class UAudioComponent;

UENUM(BlueprintType)
enum class EMAProjectileSourceType : uint8
{
	Other,
	PlayerDirect
};

/** 투사체 생성 시 CombatComponent에서 전달하는 초기화 파라미터. */
USTRUCT(BlueprintType)
struct FMAProjectileInitParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ProjectileSpeed = 10.f;

	/** 최대 비행 거리 (cm). 초과 시 자동 소멸. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Scale = 1.f;

	/** 관통할 수 있는 적의 수. 1이면 첫 적에 소멸. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Pierce = 1;

	/** 이 투사체의 직접 피해에 사용할 DamageType. 비어 있으면 기본 DamageType을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 투사체 메시에 적용할 컬러 머터리얼. PlayerState의 Attack.Color.* 태그로 결정. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UMaterialInterface* Material = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CollisionProfileName = FName("EnemyProjectile");

	/** Arc/SkyLaser 투사체의 목표 착탄 지점. Straight 계열에서는 사용 안 함. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector TargetLocation = FVector::ZeroVector;

	/**
	 * 아이템 장착 시 CombatComponent가 생성한 효과 오브젝트 목록.
	 * 투사체는 레퍼런스만 보유하며, 피격 시 OnProjectileHit을 호출한다.
	 */
	UPROPERTY(BlueprintReadWrite)
	TArray<TObjectPtr<UMA_ProjectileEffect>> Effects;

	/** 이 투사체에서 시작하는 Effect 연쇄의 기본 컨텍스트. 적중마다 복사되어 독립 HitContext가 된다. */
	UPROPERTY(BlueprintReadWrite)
	FMAEffectCascadeContext EffectContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EMAProjectileSourceType SourceType = EMAProjectileSourceType::Other;
};

/** 투사체 생명주기별로 재생되는 사운드 세트. */
USTRUCT(BlueprintType)
struct FMAProjectileSFXSet
{
	GENERATED_BODY()

	/** 투사체 최초 스폰 시 위치에서 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<TObjectPtr<USoundBase>> Spawn;

	/** 투사체 피격 시 피격 위치에서 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<TObjectPtr<USoundBase>> Hit;

	/** 투사체 소멸 시작 시 위치에서 랜덤 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TArray<TObjectPtr<USoundBase>> Destroy;

	/** 투사체가 살아있는 동안 AudioComponent로 위치를 따라가며 재생. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SFX")
	TObjectPtr<USoundBase> Loop = nullptr;
};

UCLASS()
class MOCHIADVANTURE_API AMA_ProjectileBase : public AActor, public IMA_RoomClearCleanupInterface, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_ProjectileBase();

	/** 이 투사체가 영구적으로 무시할 액터를 추가. InitializeProjectile 전에 호출해야 안전. */
	void AddIgnoredActor(AActor* Actor);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	bool IsActorIgnored(AActor* Actor) const;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> IgnoredActors;

	/** 피격 시 AI에게 전달하는 데미지. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	float Damage = 1.f;

	/** 남은 관통 횟수. 적중마다 1 감소, 0이 되면 소멸. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	int32 Pierce = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	/** 투사체 최초 스폰 시 재생할 VFX. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX")
	TObjectPtr<UNiagaraSystem> SpawnEffect;

	/** 투사체 소멸 시 재생할 VFX 목록. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX")
	TArray<TObjectPtr<UNiagaraSystem>> DestroyEffects;

	/** 투사체 피격 시 재생할 VFX 목록. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX")
	TArray<TObjectPtr<UNiagaraSystem>> HitEffects;

	/** NiagaraComponent가 자연스럽게 꺼질 때까지 기다리는 시간 (초). 이후 Actor 소멸. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX", meta = (ClampMin = "0.0"))
	float NiagaraFadeDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|VFX", meta = (ClampMin = "0.0", ToolTip = "Time after BeginPlay to disable Niagara and collision. If 0, this timer does not run."))
	float DisableTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|SFX")
	FMAProjectileSFXSet SFXSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Components")
	TObjectPtr<UAudioComponent> LoopSFXComponent;

	/** 최대 비행 거리. 수명 계산 및 Effect Info에 사용. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	float MaxRange = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	float SourceProjectileSpeed = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	TSubclassOf<UDamageType> DamageTypeClass;

	/** 스폰 위치. 탄도 계산 기준점으로 사용. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Stats")
	FVector StartLocation;

	FVector CurrentScale = FVector(1.f);

	virtual FVector GetSpawnEffectScale() const;
	virtual FVector GetDestroyEffectScale() const;
	virtual FVector GetHitEffectScale() const;
	void PlayHitSFXAtLocation(FVector HitLocation);
	void SpawnHitVFXAtLocation(FVector HitLocation);

	/** 아이템 장착 시 CombatComponent가 생성한 효과 오브젝트 목록. 피격 시 ApplyEffects에서 순회 호출. */
	UPROPERTY(VisibleAnywhere, Category = "Projectile|Effects")
	TArray<TObjectPtr<UMA_ProjectileEffect>> Effects;

	UPROPERTY(VisibleAnywhere, Category = "Projectile|Effects")
	FMAEffectCascadeContext BaseEffectContext;

	UPROPERTY(VisibleAnywhere, Category = "Projectile|Effects")
	EMAProjectileSourceType SourceType = EMAProjectileSourceType::Other;

	/** Effects 배열의 모든 효과를 HitActor에 대해 실행. 자식 투사체의 피격 처리에서 호출.
	 *  @param EffectLocation 효과 기준 위치 (피격 지점). 폭발·체인 등의 중심점으로 사용. */
	void ApplyEffects(AActor* HitActor, FVector EffectLocation);

	/** Effects 배열의 모든 효과에 OnProjectileDestroy를 호출. TryDestroy에서 호출. */
	void ApplyDestroyEffects(FVector DestroyLocation);

	/** Effects 배열의 모든 효과에 OnProjectileTick을 호출. Tick에서 호출. */
	void ApplyTickEffects(float DeltaTime);
	bool HasProjectileTickEffects() const;

	FMAProjectileEventInfo MakeProjectileEventInfo() const;

	void DispatchDestroyEffects(FVector DestroyLocation, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context);

	void StartRangeDestroyTimer(float Range, float Speed);

	UFUNCTION()
	virtual void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	bool IsEnemyProjectile() const;
	EMADamageTargetPolicy GetDamageTargetPolicy() const;
	bool CanApplyDirectDamageTo(AActor* Target) const;
	bool ShouldApplyProjectileEffects() const;
	TSubclassOf<UDamageType> ResolveDamageTypeClass(TSubclassOf<UDamageType> InDamageTypeClass = nullptr) const;
	float ComputeDamageWithDamageTypeScale(float DamageAmount, TSubclassOf<UDamageType> InDamageTypeClass = nullptr) const;
	int32 ApplyRadialDamageByTargetPolicy(
		const FVector& Origin,
		float Radius,
		float DamageAmount,
		const TArray<AActor*>& InIgnoredActors,
		TSubclassOf<UDamageType> InDamageTypeClass = nullptr
	);

	/** Pierce 소진 또는 Range 초과 시 소멸 처리. DestroyEffects 재생 후 Destroy. */
	virtual void TryDestroy();

	void PlayRandomSFXAtLocation(const TArray<TObjectPtr<USoundBase>>& Sounds, FVector Location) const;
	void PlaySpawnSFX();
	void PlayDestroySFX(FVector DestroyLocation);
	void StartLoopSFX();
	void StopLoopSFX();

	bool bDestroyPending = false;
	bool bHasProjectileTickEffects = false;

	FTimerHandle DisableTimerHandle;
	FTimerHandle RangeDestroyTimerHandle;

public:
	/** CombatComponent::SpawnProjectileAt 직후 호출. Params로 모든 런타임 수치 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Projectile")
	virtual void InitializeProjectile(const FMAProjectileInitParams& InitParams);

	const TArray<TObjectPtr<UMA_ProjectileEffect>>& GetProjectileEffects() const { return Effects; }
	EMAProjectileSourceType GetSourceType() const { return SourceType; }

	void DispatchHitEffects(AActor* HitActor, FVector EffectLocation, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context);

	UFUNCTION()
	virtual void HandleRoomClearCleanup_Implementation() override;

	UFUNCTION()
	virtual void HandleRoomTransitionCleanup_Implementation() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Collision")
	float BaseCollisionRadius = 16.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|Collision")
	FName CollisionProfileName = FName("PlayerProjectile");

	UPROPERTY(EditAnywhere, Category = "Projectile|Components")
	TObjectPtr<class USphereComponent> SphereComponent;

	UPROPERTY(EditAnywhere, Category = "Projectile|Components")
	TObjectPtr<class UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(EditAnywhere, Category = "Projectile|Components")
	TObjectPtr<class UProjectileMovementComponent> ProjectileMovementComponent;
};
