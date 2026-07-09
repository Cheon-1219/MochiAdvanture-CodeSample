#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "MA_RewardChoiceActor.generated.h"

UCLASS(meta = (DeprecatedNode, DeprecationMessage = "Deprecated. RoomClear rewards are opened directly by MA_RunGameMode."))
class MOCHIADVANTURE_API AMA_RewardChoiceActor : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_RewardChoiceActor();

protected:
	virtual void OnInteracted(AMA_CharacterBase* Player) override;
};
