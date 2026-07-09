#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Player/Effects/MA_EffectBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "UI/MA_BoostOverlayWidget.h"
#include "MA_PassiveEffect.generated.h"

class AMA_CharacterBase;
struct FMAProjectileInitParams;
struct FMAStatModifier;
struct FMAStatScaleModifier;

struct MOCHIADVANTURE_API FMAAdditionalProjectileFireContext
{
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;
	FMAProjectileInitParams SourceParams;
	FVector SpawnLocation = FVector::ZeroVector;
	FVector AimDirection = FVector::ForwardVector;
	float TargetDistance = 0.f;
	int32 SourceProjectileCount = 1;
	float SourceSpreadAngle = 0.f;
	bool bUseTargetLocation = false;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMAProjectileVolleySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Volley")
	TSubclassOf<AMA_ProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Volley")
	FMAProjectileInitParams Params;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_BoostOverlaySettings
{
	GENERATED_BODY()

	/** Boost 발동/갱신 시 화면 테두리에 재생할 오버레이 위젯 클래스. 비워두면 HUD 연출을 재생하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost Overlay", meta = (ToolTip = "Boost 발동/갱신 시 화면 테두리에 재생할 오버레이 위젯 클래스입니다. 비워두면 HUD 연출을 재생하지 않습니다."))
	TSubclassOf<UMA_BoostOverlayWidget> OverlayWidgetClass;

	/** Boost 오버레이에 사용할 색상. 같은 종류의 Boost는 같은 계열 색을 권장한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost Overlay", meta = (ToolTip = "Boost 오버레이에 사용할 색상입니다. 같은 종류의 Boost는 같은 계열 색을 권장합니다."))
	FLinearColor OverlayColor = FLinearColor::White;

	/** Boost 오버레이 강조 배율. 값이 클수록 발동/갱신 순간의 테두리 강조가 강해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost Overlay", meta = (ClampMin = "0.1", ClampMax = "2.0", ToolTip = "Boost 오버레이 강조 배율입니다. 값이 클수록 발동/갱신 순간의 테두리 강조가 강해집니다."))
	float OverlayIntensity = 1.f;
};

/**
 * 패시브 효과의 베이스 클래스.
 * 투사체 명중과 무관하게 동작하는 효과 (소환수, 정지 버프, 오라 등)에 사용.
 *
 * 아이템 장착 시 CombatComponent에서 인스턴스를 생성하고 OnActivated를 호출한다.
 * Tick이 필요한 효과는 NeedsTick()을 true로 오버라이드하면 CombatComponent가 매 프레임 OnTick을 호출한다.
 * 새 패시브 추가 시 이 클래스를 상속하고 필요한 훅만 구현한다.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew)
class MOCHIADVANTURE_API UMA_PassiveEffect : public UMA_EffectBase
{
	GENERATED_BODY()

public:
	void SetSourceEffectTag(FGameplayTag InSourceEffectTag) { SourceEffectTag = InSourceEffectTag; }
	FGameplayTag GetSourceEffectTag() const { return SourceEffectTag; }
	FName GetBoostOverlayKey() const;

	/**
	 * NeedsTick()이 true인 효과에 한해 매 프레임 호출.
	 * 정지 감지, 주기적 데미지/힐, 오라 범위 갱신 등에 사용.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "PassiveEffect")
	void OnTick(float DeltaTime, AMA_CharacterBase* Character);
	virtual void OnTick_Implementation(float DeltaTime, AMA_CharacterBase* Character) {}

	/**
	 * OnTick 호출이 필요한지 여부.
	 * 시간 기반 로직이 없는 효과는 false(기본값)로 두면 불필요한 Tick 오버헤드를 줄일 수 있다.
	 * Tick이 필요한 서브클래스에서 true를 반환하도록 오버라이드한다.
	 */
	virtual bool NeedsTick() const { return false; }

	/**
	 * CombatComponent::FireProjectile에서 한 번 호출된다.
	 * ProjectileCount가 여러 발이어도 공격 입력/AnimNotify 1회 기준으로 한 번만 호출되므로
	 * "다음 공격 1회", "매 N번째 공격" 같은 일회성 투사체 강화에 사용한다.
	 */
	virtual void ModifyProjectileOnFire(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle) {}

	/**
	 * CombatComponent::FireProjectile에서 기본 투사체와 같은 volley 안에 섞어 쏠 추가 투사체 슬롯을 수집한다.
	 * OutSlots에 추가된 슬롯은 기본 투사체와 합쳐진 전체 개수 기준 SpreadAngle로 배치된다.
	 */
	virtual void CollectProjectileVolleySlots(const FMAAdditionalProjectileFireContext& Context, TArray<FMAProjectileVolleySlot>& OutSlots, float& SpreadAngle) {}

	/**
	 * CombatComponent::FireProjectile에서 기본 투사체 스폰이 끝난 뒤 한 번 호출된다.
	 * 기본 공격 수치를 바꾸지 않고 추가 투사체를 발사하는 패시브에 사용한다.
	 */
	virtual void OnProjectileFireCompleted(const FMAAdditionalProjectileFireContext& Context) {}

protected:
	UPROPERTY(Transient)
	FGameplayTag SourceEffectTag;

	static FMAStatScaleModifier BuildScaleModifierFromBoost(const FMAStatModifier& BoostModifier);
	static FMAStatScaleModifier BuildInverseScaleModifierFromBoost(const FMAStatModifier& BoostModifier);
	static FMAStatModifier BuildFlatIntegerModifierFromBoost(const FMAStatModifier& BoostModifier, int32 Sign);
	static bool HasFlatIntegerModifier(const FMAStatModifier& BoostModifier);
	static void MergeBoostOverlaySettings(FMA_BoostOverlaySettings& Target, const FMA_BoostOverlaySettings& Source);
	void PlayBoostOverlay(AMA_CharacterBase* Character, FName EffectKey, const FMA_BoostOverlaySettings& Settings, bool bRefresh) const;
	void StopBoostOverlay(AMA_CharacterBase* Character, FName EffectKey) const;
};
