#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_RewardGrantTypes.h"

class AMA_CharacterBase;

namespace MARewardGrantUtils
{
	void ApplyRewardPayloadToCharacter(AMA_CharacterBase* Character, const FMA_RewardTokenPayload& Payload, int32 Count);
}
