#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Interface/MA_InteractableInterface.h"
#include "MA_InteractableActor.generated.h"

class USphereComponent;
class UWidgetComponent;
class UMA_RewardInfoWidget;
class AMA_CharacterBase;

/**
 * 레벨에 배치되는 반복 상호작용 액터의 베이스 클래스.
 *
 * RoomRewardActor와 달리 상호작용 후 사라지지 않으며, 횟수 제한 없이 반복 사용 가능하다.
 * InfoSphere 진입 시 MA_RewardInfoWidget을 이용해 정보 UI를 표시한다.
 * 서브클래스는 OnInteracted()를 오버라이드해 실제 효과를 구현한다.
 */
UCLASS(Abstract)
class MOCHIADVANTURE_API AMA_InteractableActor : public AActor, public IMA_InteractableInterface
{
	GENERATED_BODY()

public:
	AMA_InteractableActor();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void OnInteractTriggered_Implementation(AMA_CharacterBase* Player) override;

	/** 실제 효과 구현. 서브클래스에서 오버라이드. */
	virtual void OnInteracted(AMA_CharacterBase* Player) {}

	/** InfoWidget을 최신 InteractInfo로 갱신. 서브클래스가 상호작용 후 동적 정보를 바꿀 때 호출. */
	void RefreshInfoWidget();

	/** InfoWidget 표시. 서브클래스에서 조건부 표시를 위해 오버라이드 가능. */
	virtual void ShowInfoWidget();

	/** InfoWidget 숨김. */
	virtual void HideInfoWidget();

	/** InfoUI에 표시할 정보. 서브클래스 BeginPlay에서 동적으로 수정 가능. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interact|Info")
	FMA_RewardItemInfo InteractInfo;

	/** 사용할 InfoWidget BP 클래스. */
	UPROPERTY(EditDefaultsOnly, Category = "Interact|UI")
	TSubclassOf<UMA_RewardInfoWidget> InfoWidgetClass;

	/** InfoUI가 표시되는 감지 반경. */
	UPROPERTY(EditDefaultsOnly, Category = "Interact|UI")
	float InfoSphereRadius = 200.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interact")
	TObjectPtr<USphereComponent> InfoSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interact")
	TObjectPtr<UWidgetComponent> InfoWidgetComp;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OverlappingPlayer;

private:
	UFUNCTION()
	void OnInfoSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnInfoSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void RegisterInitialOverlappingPlayer();
	bool RegisterOverlappingPlayer(AMA_CharacterBase* Player);
	void UnregisterOverlappingPlayer(AMA_CharacterBase* Player);
	void OnPlayerInteract();

	FDelegateHandle InteractDelegateHandle;
};
