#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_InteractableActor.h"
#include "Player/Data/MA_CharacterSelectionData.h"
#include "MA_CharacterSelectActor.generated.h"

class USkeletalMeshComponent;

/**
 * Start room interactable that changes the active player character.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_CharacterSelectActor : public AMA_InteractableActor
{
	GENERATED_BODY()

public:
	AMA_CharacterSelectActor();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void OnInteracted(AMA_CharacterBase* Player) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character Selection")
	TObjectPtr<UMA_CharacterSelectionData> CharacterData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character Selection")
	TObjectPtr<USkeletalMeshComponent> PreviewMesh;

	/** If true, this actor only works while the current loaded room is Start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character Selection")
	bool bOnlyAllowDepthZero = true;

	void RefreshFromCharacterData();
};
