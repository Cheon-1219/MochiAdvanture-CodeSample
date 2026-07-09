#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/MA_DamagableInterface.h"
#include "Interface/MA_RoomClearCleanupInterface.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "MA_DamageableActor.generated.h"

struct FDamageEvent;
class AController;
class UGeometryCollection;
class UGeometryCollectionComponent;
class UMaterialInstanceDynamic;
class UBoxComponent;
class UNiagaraSystem;
class USoundBase;
class UStaticMeshComponent;
class UPrimitiveComponent;

USTRUCT()
struct MOCHIADVANTURE_API FMA_FractureImpulseParams
{
	GENERATED_BODY()

	UPROPERTY(meta = (ToolTip = "파괴 충격의 기준 위치입니다. 피격 지점 또는 폭발 중심으로 사용됩니다."))
	FVector Origin = FVector::ZeroVector;

	UPROPERTY(meta = (ToolTip = "파괴 조각이 날아갈 기본 방향입니다. 일반 피격은 탄환 진행 방향을 기준으로 계산됩니다."))
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(meta = (ToolTip = "파괴 순간 보조 물리 Impulse 강도입니다."))
	float Strength = 30000.f;

	UPROPERTY(meta = (ToolTip = "파괴 Radial Impulse가 영향을 주는 반경입니다."))
	float Radius = 250.f;

	UPROPERTY(meta = (ToolTip = "true이면 폭발 중심에서 바깥으로 퍼지는 방사형 충격을 사용합니다."))
	bool bUseRadialImpulse = false;

	UPROPERTY(meta = (ToolTip = "이 파괴를 유발한 액터입니다."))
	TObjectPtr<AActor> DamageCauser = nullptr;

	UPROPERTY(meta = (ToolTip = "이 파괴를 유발한 컨트롤러입니다."))
	TObjectPtr<AController> EventInstigator = nullptr;
};

UCLASS()
class MOCHIADVANTURE_API AMA_DamageableActor : public AActor, public IMA_DamagableInterface, public IMA_RoomClearCleanupInterface, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_DamageableActor();

	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual bool IsAlive_Implementation() const override;
	virtual void HandleRoomClearCleanup_Implementation() override;
	virtual void HandleRoomTransitionCleanup_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Damageable")
	void ResetHealth();

	UFUNCTION(BlueprintCallable, Category = "Damageable")
	void StartWarningEffect(float Duration);

	UFUNCTION(BlueprintCallable, Category = "Damageable")
	void StopWarningEffect(bool bResetScale);

	UFUNCTION(BlueprintCallable, Category = "Damageable|Support Physics")
	void WakePhysicsForSupportLoss();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "데미지를 받는 판정용 박스 충돌입니다. DamageableObject 프로파일을 사용합니다."))
	TObjectPtr<UBoxComponent> BoxCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "부서지기 전 표시할 원본 스태틱 메시입니다."))
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", DisplayName = "Health", ToolTip = "파괴되기 전까지 버틸 체력입니다. BeginPlay와 ResetHealth에서 Current Health가 이 값으로 초기화됩니다."))
	float MaxHealth = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (DisplayName = "Current Health", ToolTip = "런타임 현재 체력입니다. 에디터에서 조정할 기본 체력은 Health 값을 사용합니다."))
	float Health = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "체력이 0이 된 뒤에도 TakeDamage를 허용할지 여부입니다. 일반 파괴 오브젝트는 꺼둡니다."))
	bool bCanReceiveDamageAfterHealthDepleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "켜면 플레이어 캐릭터가 이 오브젝트와 Hit 충돌했을 때 기존 데미지/파괴 흐름으로 즉시 파괴합니다."))
	bool bBreakOnPlayerHit = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Physics", meta = (ToolTip = "부서지기 전 원본 BoxCollision에 물리 시뮬레이션을 켤지 여부입니다. 일반 고정 프롭은 꺼둡니다."))
	bool bEnablePhysicsSimulation = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Physics", meta = (ClampMin = "0.0", EditCondition = "bEnablePhysicsSimulation", ToolTip = "원본 상태에서 물리 시뮬레이션이 켜져 있을 때 피격 방향으로 주는 충격량입니다. Fracture 조각 힘과는 별개입니다."))
	float DamageImpulseStrength = 30000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Physics", meta = (ClampMin = "0.0", EditCondition = "bEnablePhysicsSimulation", ToolTip = "원본 상태 피격 Impulse에 섞을 위쪽 방향 비율입니다."))
	float DamageImpulseUpwardRatio = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ToolTip = "파괴될 때 바로 위에 얹힌 DamageableActor 후보의 물리를 깨웁니다."))
	bool bWakeSupportedDamageablesOnBreak = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", EditCondition = "bWakeSupportedDamageablesOnBreak", ToolTip = "현재 BoxCollision 상단 위로 검사할 높이입니다. 값이 클수록 멀리 위에 있는 Prop도 후보가 됩니다."))
	float SupportWakeHeight = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", EditCondition = "bWakeSupportedDamageablesOnBreak", ToolTip = "현재 BoxCollision Bounds의 XY 크기에 더할 여유 폭입니다."))
	float SupportWakeHorizontalPadding = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", EditCondition = "bWakeSupportedDamageablesOnBreak", ToolTip = "후보 Prop의 바닥이 현재 Prop 상단에서 이 거리 이상 떨어져 있으면 직접 지지 대상으로 보지 않습니다."))
	float SupportWakeMaxBottomZGap = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0", EditCondition = "bWakeSupportedDamageablesOnBreak", ToolTip = "한 번의 파괴로 깨울 수 있는 DamageableActor 최대 개수입니다."))
	int32 MaxSupportWakeCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ToolTip = "지지 상실로 물리가 켜진 Prop이 강하게 떨어져 충돌하면 체력을 0으로 만들어 파괴합니다."))
	bool bBreakOnFallImpact = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", EditCondition = "bBreakOnFallImpact", ToolTip = "낙하 충돌 파괴에 필요한 직전 하강 속도(cm/s)입니다."))
	float FallBreakDownwardSpeedThreshold = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", EditCondition = "bBreakOnFallImpact", ToolTip = "충돌 Impulse 기준 파괴 임계값입니다. 0이면 Impulse 기준을 사용하지 않습니다."))
	float FallBreakImpulseThreshold = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", ToolTip = "물리 활성 Prop이 충분히 느려진 상태로 이 시간 동안 유지되면 물리를 다시 끕니다. 0이면 자동 종료하지 않습니다."))
	float PhysicsAutoSleepDelay = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Support Physics", meta = (ClampMin = "0.0", ToolTip = "자동 물리 종료를 판단할 속도 기준(cm/s)입니다."))
	float PhysicsAutoSleepSpeedThreshold = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ToolTip = "경고 효과가 끝날 때 액터 스케일이 커지는 배율입니다."))
	float WarningTargetScaleMultiplier = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "경고 효과 중 머티리얼에 전달할 색상입니다."))
	FLinearColor WarningTargetColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "경고 효과 시작 시 머티리얼 알파 값입니다."))
	float WarningStartAlpha = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ClampMin = "0.0", ClampMax = "1.0", ToolTip = "경고 효과 목표 머티리얼 알파 값입니다."))
	float WarningTargetAlpha = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "경고 색상을 전달할 머티리얼 Vector 파라미터 이름입니다."))
	FName WarningColorParameterName = TEXT("HitFlashColor");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable", meta = (ToolTip = "경고 알파를 전달할 머티리얼 Scalar 파라미터 이름입니다."))
	FName WarningAlphaParameterName = TEXT("HitFlashAlpha");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "체력이 0이 되었을 때 Geometry Collection 파괴를 실행할지 여부입니다."))
	bool bBreakOnHealthDepleted = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "체력이 0이 되었을 때 동적으로 생성할 Geometry Collection 에셋입니다. BP에 GC 컴포넌트를 직접 추가하지 말고 이 값만 지정합니다."))
	TObjectPtr<UGeometryCollection> FracturedGeometryCollection = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "생성된 Geometry Collection 컴포넌트가 원본 액터 루트에 붙을 때 사용할 상대 Transform입니다."))
	FTransform FracturedGeometryCollectionRelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "생성된 Geometry Collection 조각에 적용할 충돌 프로파일입니다. 바닥에는 닿지만 게임플레이 길막은 하지 않는 FractureDebris 프리셋을 기본으로 사용합니다."))
	FName FracturedGeometryCollectionCollisionProfileName = TEXT("FractureDebris");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파괴 시 원본 MeshComponent를 숨길지 여부입니다."))
	bool bHideOriginalOnBreak = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파괴 시 원본 BoxCollision을 끌지 여부입니다."))
	bool bDisableCollisionOnBreak = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파편을 일정 시간 유지한 뒤 액터 전체를 제거할지 여부입니다."))
	bool bDestroyAfterBreak = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ClampMin = "0.0", ToolTip = "파괴 후 액터와 파편이 제거되기까지의 시간입니다."))
	float DestroyDelayAfterBreak = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ClampMin = "0.0", ToolTip = "파괴 순간 Geometry Collection에 적용할 물리 Impulse 강도입니다."))
	float FractureImpulseStrength = 100000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ClampMin = "0.0", ToolTip = "파괴 순간 중심에서 바깥으로 퍼지는 Radial Impulse 반경입니다."))
	float FractureRadialImpulseRadius = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ClampMin = "0.0", ToolTip = "피격 방향 파괴 Impulse에 섞을 위쪽 방향 비율입니다."))
	float FractureImpulseUpwardRatio = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파괴 시 액터 위치에 재생할 Niagara 이펙트입니다."))
	TObjectPtr<UNiagaraSystem> BreakVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파괴 이펙트 생성 시 적용할 스케일입니다."))
	FVector BreakVFXScale = FVector(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damageable|Fracture", meta = (ToolTip = "파괴 시 액터 위치에서 재생할 사운드입니다."))
	TObjectPtr<USoundBase> BreakSFX = nullptr;

	virtual void HandleDamageReceived(float DamageAmount, float CurrentHealth, float InMaxHealth, AController* EventInstigator, AActor* DamageCauser);
	virtual void HandleHealthDepleted(AController* EventInstigator, AActor* DamageCauser);
	virtual void BreakApart(AController* EventInstigator, AActor* DamageCauser, const FMA_FractureImpulseParams& ImpulseParams);

	FMA_FractureImpulseParams MakeDirectionalFractureImpulseParams(const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) const;
	FMA_FractureImpulseParams MakeRadialFractureImpulseParams(const FVector& Origin, AController* EventInstigator, AActor* DamageCauser) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Damageable")
	void OnDamageReceived(float DamageAmount, float CurrentHealth, float InMaxHealth, AController* EventInstigator, AActor* DamageCauser);

	UFUNCTION(BlueprintImplementableEvent, Category = "Damageable")
	void OnHealthDepleted(AController* EventInstigator, AActor* DamageCauser);

	UFUNCTION(BlueprintImplementableEvent, Category = "Damageable")
	void OnBroken(UGeometryCollectionComponent* FracturedComponent, AController* EventInstigator, AActor* DamageCauser);

private:
	void InitializeDynamicMaterials();
	void UpdateWarningEffect(float DeltaTime);
	void ApplyPhysicsSimulationOption();
	void ApplyDamageImpulse(const FDamageEvent& DamageEvent, AActor* DamageCauser);
	void WakeSupportedDamageablesAbove() const;
	void UpdateSupportPhysics(float DeltaTime);
	void StopSupportPhysicsMonitoring(bool bDisablePhysics);
	UGeometryCollectionComponent* CreateFracturedGeometryCollectionComponent();
	void ApplyFractureImpulseToComponent(UGeometryCollectionComponent* FracturedComponent, const FMA_FractureImpulseParams& ImpulseParams) const;
	void DisableOriginalAfterBreak();
	void PlayBreakVFX() const;
	void PlayBreakSFX() const;
	void ScheduleDestroyAfterBreak();

	UFUNCTION()
	void HandlePhysicsHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(meta = (ToolTip = "경고 효과를 위해 런타임에 생성한 동적 머티리얼 목록입니다."))
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	UPROPERTY(meta = (ToolTip = "파괴 후 현재 액터 안에 생성되어 유지 중인 Geometry Collection 컴포넌트입니다."))
	TObjectPtr<UGeometryCollectionComponent> ActiveFracturedGeometryCollectionComponent = nullptr;

	FVector WarningBaseScale = FVector::OneVector;
	float WarningDuration = 0.f;
	float WarningElapsed = 0.f;
	FVector LastPhysicsVelocity = FVector::ZeroVector;
	float PhysicsLowSpeedElapsed = 0.f;
	bool bWarningEffectActive = false;
	bool bHealthDepleted = false;
	bool bBroken = false;
	bool bSupportPhysicsActive = false;
	bool bFallBreakHandled = false;

	UPROPERTY(meta = (ToolTip = "마지막으로 받은 데미지에서 계산한 파괴 충격 파라미터입니다. 체력이 0이 될 때 사용됩니다."))
	FMA_FractureImpulseParams LastDamageFractureImpulseParams;
};
