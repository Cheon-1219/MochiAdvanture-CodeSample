#include "Room/MA_RewardChoiceActor.h"

AMA_RewardChoiceActor::AMA_RewardChoiceActor()
{
	InteractInfo.ItemName = FText::FromString(TEXT("Deprecated Reward Choice"));
	InteractInfo.Description = FText::FromString(TEXT("RoomClear rewards are handled by GameMode."));
	InteractInfo.InteractHint = FText::GetEmpty();
}

void AMA_RewardChoiceActor::OnInteracted(AMA_CharacterBase* /*Player*/)
{
	UE_LOG(LogTemp, Warning, TEXT("[RewardChoiceActor] Deprecated actor was interacted with. No reward flow is executed."));
}
