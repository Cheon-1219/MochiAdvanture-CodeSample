#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "MA_PenitentActor.generated.h"

/**
 * 레벨에 배치되는 Penitent 상호작용 액터.
 * 상호작용할 때마다 플레이어 HP를 소모하고 Soul을 지급한다.
 * HP 소모량은 상호작용할 때마다 2배로 증가한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_PenitentActor : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_PenitentActor();

protected:
	virtual void BeginPlay() override;
	virtual void OnInteracted(AMA_CharacterBase* Player) override;

	UPROPERTY(EditDefaultsOnly, Category = "Penitent", meta = (ClampMin = "0.0"))
	float HPCost = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Penitent", meta = (ClampMin = "0"))
	int32 SoulGain = 30;

private:
	void UpdateDescription();
};
