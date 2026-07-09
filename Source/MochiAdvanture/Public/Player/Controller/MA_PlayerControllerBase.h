// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Contents/MA_RewardItemInfo.h"
#include "GameFramework/PlayerController.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "MA_PlayerControllerBase.generated.h"

class UMA_PlayerHUD;
class UMA_BossHealthWidget;
class UMA_ActiveSkill;
class UMA_ActiveSkillReplaceWidget;
class UMA_PauseMenuWidget;
class UMA_RunOverviewWidget;
class UMA_RunMapWidget;
class AMA_AICharacterBase;
class AMA_CharacterBase;
class AMA_RunGameMode;

DECLARE_MULTICAST_DELEGATE(FOnInteract);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInteractHeld, float /*HeldDuration*/);
DECLARE_DELEGATE_FourParams(FMAActiveSkillReplacementFinished, bool /*bAccepted*/, int32 /*SlotIndex*/, TSubclassOf<UMA_ActiveSkill> /*ReplacedSkillClass*/, int32 /*ReplacedSkillLevel*/);
/**
 *
 */
UCLASS()
class MOCHIADVANTURE_API AMA_PlayerControllerBase : public APlayerController
{
	GENERATED_BODY()
public:
	AMA_PlayerControllerBase();

	FOnInteract OnInteract;
	FOnInteractHeld OnInteractHeld;

	void ApplyDefaultInputMode();

	UFUNCTION(BlueprintPure, Category = "UI")
	UMA_PlayerHUD* GetPlayerHUD() const { return HUD; }

	UFUNCTION(BlueprintCallable, Category = "UI")
	void CloseRunOverviewWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Run Map")
	bool OpenRunMapWidget();

	UFUNCTION(BlueprintCallable, Category = "UI|Run Map")
	void CloseRunMapWidget();

	bool OpenActiveSkillReplacementWidget(
		AMA_CharacterBase* InPlayer,
		TSubclassOf<UMA_ActiveSkill> NewSkillClass,
		const FMA_RewardItemInfo& NewSkillInfo,
		int32 NewSkillLevel,
		FMAActiveSkillReplacementFinished CompletionDelegate);

	void CloseActiveSkillReplacementWidget(bool bNotifyDeclined = true);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;

	void CreateAndInitializeHUD();
	void ConnectHUDToCharacter(APawn* InPawn) const;
	void BindBossHUDDelegates();
	void UnbindBossHUDDelegates();
	void ShowBossHealth(AMA_AICharacterBase* Boss);
	void HideBossHealth();

	void TogglePauseMenu();
	void ToggleRunOverviewWidget();

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UMA_PlayerHUD> HUDClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UMA_BossHealthWidget> BossHealthWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UMA_PauseMenuWidget> PauseMenuClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UMA_RunOverviewWidget> RunOverviewWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UMA_RunMapWidget> RunMapWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	bool bPauseGameWhenRunOverviewOpen = true;

	UPROPERTY()
	TObjectPtr<UMA_PlayerHUD> HUD;

	UPROPERTY()
	TObjectPtr<UMA_BossHealthWidget> BossHealthWidget;

	UPROPERTY()
	TObjectPtr<AMA_RunGameMode> BoundRunGameMode;

	UPROPERTY()
	TObjectPtr<UMA_PauseMenuWidget> PauseMenuInstance;

	UPROPERTY()
	TObjectPtr<UMA_RunOverviewWidget> RunOverviewWidgetInstance;

	UPROPERTY()
	TObjectPtr<UMA_RunMapWidget> RunMapWidgetInstance;

	UPROPERTY()
	TObjectPtr<UMA_ActiveSkillReplaceWidget> ActiveSkillReplaceWidgetInstance;
	
private:
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<class UInputMappingContext> IMContext;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<class UInputAction> MoveAction;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ActiveSkill1Action;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ActiveSkill2Action;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, Category = "Input", meta = (ClampMin = "0.05"))
	float InteractHoldThreshold = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> RunOverviewAction;

	void Move(const struct FInputActionValue& InputActionValue);
	void MoveReleased(const struct FInputActionValue& InputActionValue);
	void Look(const struct FInputActionValue& InputActionValue);
	void Attack(const struct FInputActionValue& InputActionValue);
	void AttackReleased(const struct FInputActionValue& InputActionValue);
	void Dodge(const struct FInputActionValue& InputActionValue);
	void ActiveSkill1(const struct FInputActionValue& InputActionValue);
	void ActiveSkill2(const struct FInputActionValue& InputActionValue);
	void InteractStarted(const struct FInputActionValue& InputActionValue);
	void InteractCompleted(const struct FInputActionValue& InputActionValue);
	void TryActivateActiveSkillSlot(int32 SlotIndex);
	FVector GetCameraRelativeMoveWorldDir(const AMA_CharacterBase* InCharacter) const;

	UFUNCTION()
	void HandleRunMapNodeSelected(int32 NodeID);

	UFUNCTION()
	void HandleRunMapExitAnimationFinished();

	void FinishPendingRunMapNodeSelection();

	UFUNCTION()
	void HandleBossSpawned(AMA_AICharacterBase* Boss);

	UFUNCTION()
	void HandleBossDefeated();

	UFUNCTION()
	void HandleRoomTransitionStarted(FName NextLevelName);

	UFUNCTION()
	void HandleActiveSkillReplaceSlotSelected(int32 SlotIndex);

	UFUNCTION()
	void HandleActiveSkillReplaceDeclined();

	void FinishActiveSkillReplacement(bool bAccepted, int32 SlotIndex, TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass, int32 ReplacedSkillLevel);

	/** Move() 호출 시 매 프레임 갱신. 키를 떼면 0으로 리셋. Dodge 방향 결정에 사용. */
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	FGeneratedRoomResult PendingRunMapRoomResult;
	bool bRunOverviewPausedGame = false;
	bool bRunMapPausedGame = false;
	bool bActiveSkillReplacementPausedGame = false;
	bool bPendingRunMapRoomTransition = false;
	bool bInteractPressed = false;
	double InteractPressedTime = 0.0;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> PendingActiveSkillReplacePlayer;

	UPROPERTY()
	TSubclassOf<UMA_ActiveSkill> PendingActiveSkillClass;

	UPROPERTY()
	FMA_RewardItemInfo PendingActiveSkillInfo;

	int32 PendingActiveSkillLevel = 1;

	FMAActiveSkillReplacementFinished PendingActiveSkillReplacementDelegate;
};
