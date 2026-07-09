#pragma once

#include "Engine/EngineTypes.h"

namespace MACollisionChannels
{
	inline constexpr ECollisionChannel PlayerProjectile = ECC_GameTraceChannel1;
	inline constexpr ECollisionChannel Wall = ECC_GameTraceChannel2;
	inline constexpr ECollisionChannel EnemyProjectile = ECC_GameTraceChannel3;
	inline constexpr ECollisionChannel PlayerCharacter = ECC_GameTraceChannel4;
	inline constexpr ECollisionChannel EnemyCharacter = ECC_GameTraceChannel5;
	inline constexpr ECollisionChannel Ground = ECC_GameTraceChannel6;
	inline constexpr ECollisionChannel DamageableObject = ECC_GameTraceChannel7;
	inline constexpr ECollisionChannel IgnoreEnemyWall = ECC_GameTraceChannel8;
}
