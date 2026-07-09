#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "Room/MA_RoomRewardActor.h"
#include "MA_SealedRoomActor.generated.h"

class AMA_CharacterBase;
class AMA_SealedRoomActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSealedRoomItemSelected, AMA_SealedRoomActor*, SelectedItem);

UCLASS(HideCategories = ("Interact"))
class MOCHIADVANTURE_API AMA_SealedRoomActor : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_SealedRoomActor();

	void AssignReward(TSoftClassPtr<AMA_RoomRewardActor> ItemClass, EMA_RewardRarity Rarity);
	void ClearReward();

	const TMap<EMA_RewardRarity, float>& GetRarityWeights() const { return RarityWeights; }
	TSoftClassPtr<AMA_RoomRewardActor> GetCurrentItemClass() const { return CurrentItemClass; }
	bool HasItem() const { return bHasItem; }

	UFUNCTION(BlueprintCallable, Category = "Sealed Room")
	void SetChoiceActive(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Sealed Room")
	void ExpireChoice();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Sealed Room")
	bool IsChoiceSelected() const { return bSelected; }

	UPROPERTY(BlueprintAssignable, Category = "Sealed Room")
	FOnSealedRoomItemSelected OnSealedRoomItemSelected;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnInteracted(AMA_CharacterBase* Player) override;
	virtual void ShowInfoWidget() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Sealed Room")
	void OnSealedRoomItemSelectedEvent(AMA_CharacterBase* Player);

	UFUNCTION(BlueprintImplementableEvent, Category = "Sealed Room")
	void OnSealedRoomItemExpired();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sealed Room|Reward")
	TMap<EMA_RewardRarity, float> RarityWeights;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sealed Room|State")
	bool bSelected = false;

private:
	bool GrantRewardTo(AMA_CharacterBase* Player);

	UPROPERTY()
	TObjectPtr<AMA_RoomRewardActor> SpawnedItem;

	TSoftClassPtr<AMA_RoomRewardActor> CurrentItemClass;
	EMA_RewardRarity CurrentRarity = EMA_RewardRarity::None;
	bool bHasItem = false;
};
