#include "Player/Minion/MA_Philippus.h"

#include "Player/MA_CharacterBase.h"

void AMA_Philippus::InitializeMinion(AMA_CharacterBase* OwnerCharacter)
{
	Super::InitializeMinion(OwnerCharacter);

	if (BaseFireInterval > 0.f)
	{
		const float EffectiveFireInterval = ComputeEffectiveFireInterval(BaseFireInterval, GetCurrentOwnerStats());
		GetWorldTimerManager().SetTimer(
			FireTimerHandle, this, &AMA_Philippus::OnFireTimer, FMath::Max(EffectiveFireInterval, 0.05f), true
		);
	}
}

void AMA_Philippus::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(FireTimerHandle);

	Super::EndPlay(EndPlayReason);
}

void AMA_Philippus::OnFireTimer()
{
	FireAtNearestEnemy();
}
