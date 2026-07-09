#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "MA_BaseNPC.generated.h"

class USphereComponent;
class UWidgetComponent;
class UTexture2D;
class UMA_BaseNPCWidget;
class UMA_SimpleTextWidget;
class AMA_CharacterBase;

USTRUCT(BlueprintType)
struct FMA_NPCChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	FName ChoiceId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	FText ChoiceText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	FText ChoiceDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	bool bCloseAfterSelected = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Choice")
	FName NextNodeId = NAME_None;
};

USTRUCT(BlueprintType)
struct FMA_NPCDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Dialogue")
	FName NodeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Dialogue", meta = (MultiLine = "true"))
	FText BodyText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Dialogue", meta = (TitleProperty = "ChoiceText"))
	TArray<FMA_NPCChoice> Choices;
};

UCLASS(Abstract)
class MOCHIADVANTURE_API AMA_BaseNPC : public AActor, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_BaseNPC();

	void CloseNPC(bool bShowInteractWidget = true);
	void ShowInfoWidget();
	void HideInfoWidget();

	UFUNCTION(BlueprintCallable, Category = "NPC")
	void DisableNPCActor();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NPC|UI")
	FText GetNPCDisplayName() const { return NPCDisplayName; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NPC|UI")
	FText GetNPCDescription() const { return NPCDescription; }

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintPure, Category = "NPC|Dialogue")
	FText GetNPCBodyText() const;
	virtual FText GetNPCBodyText_Implementation() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NPC|UI")
	UTexture2D* GetNPCPortrait() const { return NPCPortrait; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NPC")
	AMA_CharacterBase* GetInteractingPlayer() const { return InteractingPlayer ? InteractingPlayer : OverlappingPlayer; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "NPC|Dialogue")
	FName GetCurrentDialogueNodeId() const { return CurrentNodeId; }

	UFUNCTION(BlueprintCallable, Category = "NPC|Dialogue")
	bool SetCurrentDialogueNode(FName NodeId);

	UFUNCTION(BlueprintCallable, Category = "NPC|Dialogue")
	void ResetNPCDialogue();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NPC|Choice")
	TArray<FMA_NPCChoice> GetNPCChoices();
	virtual TArray<FMA_NPCChoice> GetNPCChoices_Implementation();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NPC|Choice")
	void HandleNPCChoiceSelected(FName ChoiceId, int32 ChoiceIndex);
	virtual void HandleNPCChoiceSelected_Implementation(FName ChoiceId, int32 ChoiceIndex);

	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual bool CanUseNPCChoice(FName ChoiceId, int32 ChoiceIndex) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UWidgetComponent> InfoWidgetComp;

	UPROPERTY(EditDefaultsOnly, Category = "NPC|UI")
	TSubclassOf<UMA_BaseNPCWidget> NPCWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "NPC|UI")
	TSubclassOf<UMA_SimpleTextWidget> InfoWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|UI")
	FText NPCDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|UI", meta = (MultiLine = "true"))
	FText NPCDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|UI")
	TObjectPtr<UTexture2D> NPCPortrait;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Dialogue")
	FName StartNodeId = FName(TEXT("Start"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Dialogue", meta = (TitleProperty = "NodeId"))
	TArray<FMA_NPCDialogueNode> DialogueNodes;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "NPC|Dialogue")
	FName CurrentNodeId;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "NPC")
	bool bNPCActorDisabled = false;

	UFUNCTION(BlueprintNativeEvent, Category = "NPC|UI")
	void OnNPCWidgetOpened();
	virtual void OnNPCWidgetOpened_Implementation();

	const FMA_NPCDialogueNode* FindDialogueNode(FName NodeId) const;

	FGameplayTag InteractCCTag;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OverlappingPlayer;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> InteractingPlayer;

	UPROPERTY()
	TObjectPtr<UMA_BaseNPCWidget> NPCWidget;

private:
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void RegisterInitialOverlappingPlayer();
	bool RegisterOverlappingPlayer(AMA_CharacterBase* Player);
	void UnregisterOverlappingPlayer(AMA_CharacterBase* Player);
	void OnPlayerInteract();
	void OpenNPC();

	FDelegateHandle InteractHandle;
};
