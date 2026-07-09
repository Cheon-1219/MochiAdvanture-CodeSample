#pragma once

#include "CoreMinimal.h"
#include "NavAreas/NavArea.h"
#include "MA_NavArea_Hazard.generated.h"

/**
 * Passable navigation area with a high traversal cost.
 * Use this for hazards that AI should avoid when another route exists.
 */
UCLASS()
class MOCHIADVANTURE_API UMA_NavArea_Hazard : public UNavArea
{
	GENERATED_BODY()

public:
	UMA_NavArea_Hazard();
};
