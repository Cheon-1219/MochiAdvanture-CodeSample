#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_RoomExitPortal.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * 서브레벨에 배치되는 출구 포탈.
 * 기본적으로 잠겨 있으며 GameMode::UnlockExitPortals() 호출 시 활성화.
 * 출구 후보가 할당되어 있으면 해당 방으로 직접 이동하고, 후보가 없으면 기존 RunMap UI 흐름으로 fallback한다.
 * 잠금/해제 비주얼은 OnPortalLocked / OnPortalUnlocked Blueprint 이벤트에서 구현.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomExitPortal : public AActor
{
	GENERATED_BODY()

public:
	AMA_RoomExitPortal();

	/** GameMode가 보상 완료 후 호출. 다음 방 출구를 활성화한다. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void Unlock();

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void LockPortal();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Portal")
	bool IsUnlocked() const { return bUnlocked; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Portal|Visual")
	FLinearColor GetPortalGlowColor() const { return PortalGlowColor; }

	/** HUD 호환용 기존 이름. 실제 PointLight는 더 이상 생성하지 않는다. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Portal|Visual")
	FLinearColor GetPortalLightColor() const { return PortalGlowColor; }

	/** BeginPlay 및 잠금 상태 복원 시 Blueprint에서 잠금 비주얼 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal")
	void OnPortalLocked();

	/** 포탈 활성화 시 Blueprint에서 해제 비주얼 처리 구현. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal")
	void OnPortalUnlocked();

protected:
	virtual void BeginPlay() override;
	virtual bool StartPortalTransition();

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (ToolTip = "플레이어와의 오버랩을 감지하는 포탈 트리거 박스입니다. 잠금 상태에서는 비활성화됩니다."))
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (ToolTip = "포탈의 기본 메시 컴포넌트입니다. 잠금/해제 비주얼의 기준 컴포넌트로 사용합니다."))
	TObjectPtr<UStaticMeshComponent> MeshComp;

	/** 해제 시 스폰할 포탈 비주얼 BP. 비워두면 C++은 트리거만 활성화한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Visual", meta = (ToolTip = "포탈이 해제될 때 스폰할 비주얼 액터 클래스입니다. 비워두면 C++은 트리거만 활성화합니다."))
	TSubclassOf<AActor> UnlockedPortalVisualClass;

	/** 스폰된 비주얼 BP를 이 포탈 기준으로 배치할 상대 Transform. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Visual", meta = (ToolTip = "해제 비주얼 액터를 포탈 기준으로 배치할 상대 Transform입니다."))
	FTransform UnlockedPortalVisualRelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal|Visual", meta = (ToolTip = "포탈 UI나 비주얼에서 사용할 기본 발광 색상입니다. RoomChoicePortal에서도 후보 표시 색상에 활용할 수 있습니다."))
	FLinearColor PortalGlowColor = FLinearColor(0.45f, 0.75f, 1.0f, 1.0f);

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Portal|Visual", meta = (ToolTip = "현재 인스턴스에 스폰된 해제 비주얼 액터입니다. 포탈이 다시 잠기면 정리됩니다."))
	TObjectPtr<AActor> SpawnedUnlockedPortalVisual;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (ToolTip = "현재 포탈이 열려 있어 플레이어가 사용할 수 있는지 여부입니다."))
	bool bUnlocked = false;

	/** Overlap 이벤트 중복 발동 방지 플래그. */
	bool bTransitionTriggered = false;
};
