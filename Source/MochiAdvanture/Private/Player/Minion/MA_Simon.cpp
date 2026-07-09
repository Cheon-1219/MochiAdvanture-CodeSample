#include "Player/Minion/MA_Simon.h"

#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_CombatComponent.h"

void AMA_Simon::InitializeMinion(AMA_CharacterBase* OwnerCharacter)
{
	Super::InitializeMinion(OwnerCharacter);

	if (UMA_CombatComponent* CombatComp = OwnerCharacter->GetMACombatComponent())
	{
		AttackDelegateHandle = CombatComp->OnAttackFired.AddUObject(this, &AMA_Simon::OnPlayerAttacked);
	}
}

void AMA_Simon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CachedOwner)
	{
		if (UMA_CombatComponent* CombatComp = CachedOwner->GetMACombatComponent())
		{
			CombatComp->OnAttackFired.Remove(AttackDelegateHandle);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AMA_Simon::OnPlayerAttacked()
{
	FireAtNearestEnemy();
}
