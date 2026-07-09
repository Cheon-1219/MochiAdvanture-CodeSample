#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_DamageableActor.h"
#include "MA_ExplosiveDamageableActor.generated.h"

class AMA_TelegraphActor;
class UCameraShakeBase;
class UDamageType;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
struct FOverlapResult;

UCLASS()
class MOCHIADVANTURE_API AMA_ExplosiveDamageableActor : public AMA_DamageableActor
{
	GENERATED_BODY()

public:
	AMA_ExplosiveDamageableActor();

	virtual void Tick(float DeltaTime) override;
	virtual void HandleRoomClearCleanup_Implementation() override;
	virtual void HandleRoomTransitionCleanup_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Damageable")
	void StartFuse(AController* EventInstigator, AActor* DamageCauser);

	UFUNCTION(BlueprintCallable, Category = "Damageable")
	void Explode();

protected:
	virtual void HandleHealthDepleted(AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "체력이 0이 된 뒤 폭발하기까지 기다리는 시간입니다."))
	float FuseDuration = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "폭발 범위 안의 대상에게 적용할 데미지입니다."))
	float ExplosionDamage = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "폭발 데미지와 방사형 파괴 충격이 적용되는 반경입니다."))
	float ExplosionRadius = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 데미지에 사용할 DamageType입니다. 비어 있으면 기본 DamageType으로 처리됩니다."))
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 처리가 끝난 뒤 액터를 제거할지 여부입니다. Fracture 파편 유지 시간과 함께 동작합니다."))
	bool bDestroyAfterExplosion = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 데미지 판정을 디버그로 그릴지 여부입니다."))
	bool bDrawDebugDamage = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "폭발 디버그 판정을 화면에 유지할 시간입니다."))
	float DebugDrawTime = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 전 경고 범위를 표시할 Telegraph 액터 클래스입니다."))
	TSubclassOf<AMA_TelegraphActor> TelegraphActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 경고 Telegraph에 사용할 머티리얼입니다."))
	TObjectPtr<UMaterialInterface> TelegraphMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 경고 Telegraph의 절반 크기입니다."))
	FVector2D TelegraphHalfExtent = FVector2D(250.f, 250.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 경고 Telegraph를 액터 기준으로 배치할 상대 Transform입니다."))
	FTransform TelegraphOffsetTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "폭발 경고 Telegraph를 바닥에 붙이기 위해 액터 위쪽에서 아래로 검사할 거리입니다."))
	float TelegraphGroundTraceDistance = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "바닥 Trace에 성공했을 때 Telegraph를 지면에서 살짝 띄우는 높이입니다."))
	float TelegraphGroundOffset = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "바닥 Trace 실패 시 액터 위치보다 아래에 Telegraph를 둘 fallback 높이입니다."))
	float TelegraphFallbackBelowActor = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 시 재생할 Niagara 이펙트입니다."))
	TObjectPtr<UNiagaraSystem> ExplosionVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 이펙트 생성 시 적용할 스케일입니다."))
	FVector ExplosionVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 시 액터 위치에서 재생할 사운드입니다."))
	TObjectPtr<USoundBase> ExplosionSFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "폭발 시 재생할 카메라 셰이크 클래스입니다."))
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "카메라 셰이크가 최대 세기로 적용되는 안쪽 반경입니다."))
	float ShakeInnerRadius = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "카메라 셰이크가 감쇠되어 적용되는 바깥 반경입니다."))
	float ShakeOuterRadius = 1000.f;

private:
	AMA_TelegraphActor* SpawnExplosionTelegraph();
	void DestroyExplosionTelegraph();
	void UpdateExplosionTelegraphTransform();
	void ApplyExplosionDamage();
	void PlayExplosionVFX();
	void PlayExplosionSFX();
	void PlayExplosionCameraShake();
	void ApplyDamageToUniqueTargets(const TArray<FOverlapResult>& OverlapResults);

	UPROPERTY(meta = (ToolTip = "폭발 전 현재 표시 중인 Telegraph 액터입니다."))
	TObjectPtr<AMA_TelegraphActor> ActiveTelegraph = nullptr;

	UPROPERTY(meta = (ToolTip = "Fuse를 시작하게 만든 컨트롤러입니다. 폭발 데미지 Instigator로 사용됩니다."))
	TObjectPtr<AController> FuseInstigatorController = nullptr;

	UPROPERTY(meta = (ToolTip = "Fuse를 시작하게 만든 액터입니다. 폭발 데미지 Causer로 사용됩니다."))
	TObjectPtr<AActor> FuseDamageCauser = nullptr;

	FTimerHandle FuseTimerHandle;
	bool bFuseStarted = false;
	bool bExploded = false;
};
