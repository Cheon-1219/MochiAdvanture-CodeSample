#include "Contents/MA_PenitentNPC.h"

#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Subsystem/MA_RunSubsystem.h"

AMA_PenitentNPC::AMA_PenitentNPC()
{
}

bool AMA_PenitentNPC::TryHPToSoul()
{
	if (!OverlappingPlayer) return false;

	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;

	UMA_RunSubsystem* RunSub = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSub) return false;

	if (HPCost <= 0.f || SoulGain <= 0) return false;

	UGameplayStatics::ApplyDamage(OverlappingPlayer, HPCost, nullptr, this, nullptr);
	RunSub->AddSouls(SoulGain);
	HPCost *= 2.f;
	return true;
}
