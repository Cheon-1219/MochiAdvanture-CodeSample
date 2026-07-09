// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Controller/MA_PlayerControllerBase.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "AI/MA_AICharacterBase.h"
#include "GameMode/MA_RunGameMode.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Controller/MA_CheatManager.h"
#include "UI/MA_ActiveSkillReplaceWidget.h"
#include "UI/MA_BossHealthWidget.h"
#include "UI/MA_PlayerHUD.h"
#include "UI/MA_PauseMenuWidget.h"
#include "UI/MA_RunMapWidget.h"
#include "UI/MA_RunOverviewWidget.h"
#include "Subsystem/MA_RoomStreamingSubsystem.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Kismet/GameplayStatics.h"

AMA_PlayerControllerBase::AMA_PlayerControllerBase()
{
	CheatClass = UMA_CheatManager::StaticClass();
	bShowMouseCursor = true;
}

void AMA_PlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();

	ApplyDefaultInputMode();

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	
	if (Subsystem && IMContext)
	{
		Subsystem->AddMappingContext(IMContext, 0);
	}
	else if (!IMContext)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] IMContext is null. Input mapping context was not added."));
	}
	
	CreateAndInitializeHUD();
	ConnectHUDToCharacter(GetPawn());
	BindBossHUDDelegates();
}

void AMA_PlayerControllerBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseActiveSkillReplacementWidget(false);
	CloseRunMapWidget();
	UnbindBossHUDDelegates();
	HideBossHealth();

	Super::EndPlay(EndPlayReason);
}

void AMA_PlayerControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	ConnectHUDToCharacter(InPawn);
}

void AMA_PlayerControllerBase::SetupInputComponent()
{
	Super::SetupInputComponent();
	
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

	if (PauseAction)
	{
		PauseAction->bTriggerWhenPaused = true;
	}
	if (RunOverviewAction)
	{
		RunOverviewAction->bTriggerWhenPaused = true;
	}
	
	EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMA_PlayerControllerBase::Move);
	EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMA_PlayerControllerBase::MoveReleased);
	EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMA_PlayerControllerBase::Look);
	EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Triggered,  this, &AMA_PlayerControllerBase::Attack);
	EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Completed,  this, &AMA_PlayerControllerBase::AttackReleased);
	EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::Dodge);
	if (ActiveSkill1Action)
	{
		EnhancedInputComponent->BindAction(ActiveSkill1Action, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::ActiveSkill1);
	}
	if (ActiveSkill2Action)
	{
		EnhancedInputComponent->BindAction(ActiveSkill2Action, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::ActiveSkill2);
	}
	EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::InteractStarted);
	EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &AMA_PlayerControllerBase::InteractCompleted);
	EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Canceled, this, &AMA_PlayerControllerBase::InteractCompleted);
	EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::TogglePauseMenu);
	if (RunOverviewAction)
	{
		EnhancedInputComponent->BindAction(RunOverviewAction, ETriggerEvent::Started, this, &AMA_PlayerControllerBase::ToggleRunOverviewWidget);
	}
}

void AMA_PlayerControllerBase::ApplyDefaultInputMode()
{
	SetShowMouseCursor(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	SetInputMode(InputMode);
}

void AMA_PlayerControllerBase::CreateAndInitializeHUD()
{
	if (!HUDClass) return;
	if (HUD) return;
	
	HUD = CreateWidget<UMA_PlayerHUD>(this, HUDClass);
	if (!HUD) return;
	
	HUD->AddToViewport();
	HUD->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AMA_PlayerControllerBase::ConnectHUDToCharacter(APawn* InPawn) const
{
	if (!HUD) return;
	
	AMA_CharacterBase* Chara = Cast<AMA_CharacterBase>(InPawn);
	if (!Chara) return;
	
	HUD->InitializeHUD(Chara);
}

void AMA_PlayerControllerBase::BindBossHUDDelegates()
{
	AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr);
	if (!GM || BoundRunGameMode == GM)
	{
		return;
	}

	UnbindBossHUDDelegates();

	BoundRunGameMode = GM;
	BoundRunGameMode->OnBossSpawned.AddDynamic(this, &AMA_PlayerControllerBase::HandleBossSpawned);
	BoundRunGameMode->OnBossDefeated.AddDynamic(this, &AMA_PlayerControllerBase::HandleBossDefeated);
	BoundRunGameMode->OnRoomTransitionStarted.AddDynamic(this, &AMA_PlayerControllerBase::HandleRoomTransitionStarted);
}

void AMA_PlayerControllerBase::UnbindBossHUDDelegates()
{
	if (!BoundRunGameMode)
	{
		return;
	}

	BoundRunGameMode->OnBossSpawned.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleBossSpawned);
	BoundRunGameMode->OnBossDefeated.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleBossDefeated);
	BoundRunGameMode->OnRoomTransitionStarted.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleRoomTransitionStarted);
	BoundRunGameMode = nullptr;
}

void AMA_PlayerControllerBase::ShowBossHealth(AMA_AICharacterBase* Boss)
{
	if (!IsValid(Boss) || !BossHealthWidgetClass)
	{
		return;
	}

	if (!BossHealthWidget)
	{
		BossHealthWidget = CreateWidget<UMA_BossHealthWidget>(this, BossHealthWidgetClass);
	}

	if (!BossHealthWidget)
	{
		return;
	}

	BossHealthWidget->InitializeBoss(Boss);
	if (!BossHealthWidget->IsInViewport())
	{
		BossHealthWidget->AddToViewport(5);
	}
	BossHealthWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AMA_PlayerControllerBase::HideBossHealth()
{
	if (!BossHealthWidget)
	{
		return;
	}

	BossHealthWidget->ReleaseBoss();
	BossHealthWidget->RemoveFromParent();
	BossHealthWidget = nullptr;
}

void AMA_PlayerControllerBase::Move(const struct FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();

	LastMoveInput = InputAxisVector;

	// const FRotator Rotation = GetControlRotation();
	// const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);
	//
	// const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	// const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	//
	// if (APawn* ControlledPawn = GetPawn<APawn>())
	// {
	// 	ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
	// 	ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
	// }

	APawn* ControlledPawn = GetPawn<APawn>();
	if (!ControlledPawn) return;

	FVector ForwardDirection = FVector::ForwardVector;
	FVector RightDirection = FVector::RightVector;

	if (APlayerCameraManager* CameraManager = PlayerCameraManager)
	{
		const FRotator CameraRotation = CameraManager->GetCameraRotation();
		const FRotator CameraYawRotation(0.f, CameraRotation.Yaw, 0.f);

		ForwardDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::X);
		RightDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::Y);
	}

	static const FGameplayTag InvertTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.InvertMoveInput"));
	AMA_CharacterBase* MACharacter = Cast<AMA_CharacterBase>(ControlledPawn);
	const float InvertScale = (MACharacter && MACharacter->HasEffectiveTag(InvertTag)) ? -1.f : 1.f;

	ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y * InvertScale);
	ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X * InvertScale);
}

void AMA_PlayerControllerBase::MoveReleased(const struct FInputActionValue& InputActionValue)
{
	LastMoveInput = FVector2D::ZeroVector;
}

// TODO:: MA Look은 전혀 필요가 없지만, 일단 냅둠!
void AMA_PlayerControllerBase::Look(const struct FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();

	AddYawInput(InputAxisVector.X * 0.3);
	AddPitchInput(InputAxisVector.Y * 0.3);
}

void AMA_PlayerControllerBase::Attack(const struct FInputActionValue& InputActionValue)
{
	AMA_CharacterBase* Actor = GetPawn<AMA_CharacterBase>();
	if (!Actor) return;

	Actor->Attack();
}

void AMA_PlayerControllerBase::AttackReleased(const struct FInputActionValue& InputActionValue)
{
	AMA_CharacterBase* Actor = GetPawn<AMA_CharacterBase>();
	if (!Actor) return;

	Actor->AttackReleased();
}

void AMA_PlayerControllerBase::Dodge(const struct FInputActionValue& InputActionValue)
{
	AMA_CharacterBase* InCharacter = GetPawn<AMA_CharacterBase>();
	if (!InCharacter) return;

	const FVector DodgeDir = GetCameraRelativeMoveWorldDir(InCharacter);

	FMADodgeInputContext InputContext;
	InputContext.MoveWorldDir = DodgeDir;
	InputContext.bHasMoveWorldDir = !DodgeDir.IsNearlyZero();
	InputContext.AimWorldLocation = InCharacter->GetIntersection();
	InputContext.bHasAimWorldLocation = !InputContext.AimWorldLocation.IsNearlyZero();
	InCharacter->Dodge(InputContext);
}

void AMA_PlayerControllerBase::ActiveSkill1(const struct FInputActionValue& InputActionValue)
{
	TryActivateActiveSkillSlot(0);
}

void AMA_PlayerControllerBase::ActiveSkill2(const struct FInputActionValue& InputActionValue)
{
	TryActivateActiveSkillSlot(1);
}

void AMA_PlayerControllerBase::TryActivateActiveSkillSlot(int32 SlotIndex)
{
	AMA_CharacterBase* InCharacter = GetPawn<AMA_CharacterBase>();
	if (!InCharacter)
	{
		return;
	}

	const FVector MoveWorldDir = GetCameraRelativeMoveWorldDir(InCharacter);

	FMAActiveSkillInputContext InputContext;
	InputContext.MoveWorldDir = MoveWorldDir;
	InputContext.bHasMoveWorldDir = !MoveWorldDir.IsNearlyZero();
	InputContext.AimWorldLocation = InCharacter->GetIntersection();
	InputContext.bHasAimWorldLocation = !InputContext.AimWorldLocation.IsNearlyZero();
	InCharacter->ActivateActiveSkill(SlotIndex, InputContext);
}

FVector AMA_PlayerControllerBase::GetCameraRelativeMoveWorldDir(const AMA_CharacterBase* InCharacter) const
{
	FVector ForwardDirection = FVector::ForwardVector;
	FVector RightDirection = FVector::RightVector;

	if (APlayerCameraManager* CameraManager = PlayerCameraManager)
	{
		const FRotator CameraYawRotation(0.f, CameraManager->GetCameraRotation().Yaw, 0.f);
		ForwardDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::X);
		RightDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::Y);
	}

	static const FGameplayTag InvertTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.InvertMoveInput"));
	const float InvertScale = (InCharacter && InCharacter->HasEffectiveTag(InvertTag)) ? -1.f : 1.f;
	return (ForwardDirection * LastMoveInput.Y + RightDirection * LastMoveInput.X).GetSafeNormal() * InvertScale;
}

void AMA_PlayerControllerBase::InteractStarted(const struct FInputActionValue& InputActionValue)
{
	bInteractPressed = true;
	InteractPressedTime = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
}

void AMA_PlayerControllerBase::InteractCompleted(const struct FInputActionValue& InputActionValue)
{
	if (!bInteractPressed)
	{
		return;
	}

	const double Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : FPlatformTime::Seconds();
	const float HeldDuration = static_cast<float>(Now - InteractPressedTime);
	bInteractPressed = false;
	InteractPressedTime = 0.0;

	if (HeldDuration >= InteractHoldThreshold)
	{
		OnInteractHeld.Broadcast(HeldDuration);
		return;
	}

	OnInteract.Broadcast();
}

void AMA_PlayerControllerBase::HandleBossSpawned(AMA_AICharacterBase* Boss)
{
	ShowBossHealth(Boss);
}

void AMA_PlayerControllerBase::HandleBossDefeated()
{
	HideBossHealth();
}

void AMA_PlayerControllerBase::HandleRoomTransitionStarted(FName NextLevelName)
{
	CloseActiveSkillReplacementWidget(false);
	HideBossHealth();
}

bool AMA_PlayerControllerBase::OpenActiveSkillReplacementWidget(
	AMA_CharacterBase* InPlayer,
	TSubclassOf<UMA_ActiveSkill> NewSkillClass,
	const FMA_RewardItemInfo& NewSkillInfo,
	int32 NewSkillLevel,
	FMAActiveSkillReplacementFinished CompletionDelegate)
{
	if (!IsValid(InPlayer) || !NewSkillClass)
	{
		return false;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	TSubclassOf<UMA_ActiveSkillReplaceWidget> WidgetClass = Settings
		? Settings->ActiveSkillReplaceWidgetClass.LoadSynchronous()
		: nullptr;
	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ActiveSkillReplace] ActiveSkillReplaceWidgetClass is not configured."));
		return false;
	}

	CloseActiveSkillReplacementWidget(false);

	ActiveSkillReplaceWidgetInstance = CreateWidget<UMA_ActiveSkillReplaceWidget>(this, WidgetClass);
	if (!ActiveSkillReplaceWidgetInstance)
	{
		return false;
	}

	PendingActiveSkillReplacePlayer = InPlayer;
	PendingActiveSkillClass = NewSkillClass;
	PendingActiveSkillInfo = NewSkillInfo;
	PendingActiveSkillLevel = FMath::Max(1, NewSkillLevel);
	PendingActiveSkillReplacementDelegate = CompletionDelegate;

	ActiveSkillReplaceWidgetInstance->InitializeReplacement(InPlayer, NewSkillClass, NewSkillInfo);
	ActiveSkillReplaceWidgetInstance->OnReplaceSlotSelected.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceSlotSelected);
	ActiveSkillReplaceWidgetInstance->OnReplaceSlotSelected.AddDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceSlotSelected);
	ActiveSkillReplaceWidgetInstance->OnReplaceDeclined.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceDeclined);
	ActiveSkillReplaceWidgetInstance->OnReplaceDeclined.AddDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceDeclined);
	ActiveSkillReplaceWidgetInstance->AddToViewport(160);

	if (!UGameplayStatics::IsGamePaused(this))
	{
		UGameplayStatics::SetGamePaused(this, true);
		bActiveSkillReplacementPausedGame = true;
	}
	else
	{
		bActiveSkillReplacementPausedGame = false;
	}

	SetShowMouseCursor(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveSkillReplaceWidgetInstance->TakeWidget());
	SetInputMode(InputMode);
	FlushPressedKeys();
	return true;
}

void AMA_PlayerControllerBase::CloseActiveSkillReplacementWidget(bool bNotifyDeclined)
{
	const bool bHadPendingReplacement = ActiveSkillReplaceWidgetInstance || PendingActiveSkillReplacementDelegate.IsBound();

	if (ActiveSkillReplaceWidgetInstance)
	{
		ActiveSkillReplaceWidgetInstance->OnReplaceSlotSelected.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceSlotSelected);
		ActiveSkillReplaceWidgetInstance->OnReplaceDeclined.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceDeclined);
		ActiveSkillReplaceWidgetInstance->RemoveFromParent();
		ActiveSkillReplaceWidgetInstance = nullptr;
	}

	if (bActiveSkillReplacementPausedGame)
	{
		UGameplayStatics::SetGamePaused(this, false);
		bActiveSkillReplacementPausedGame = false;
	}

	if (bNotifyDeclined && bHadPendingReplacement)
	{
		FinishActiveSkillReplacement(false, INDEX_NONE, nullptr, 1);
		return;
	}

	PendingActiveSkillReplacePlayer = nullptr;
	PendingActiveSkillClass = nullptr;
	PendingActiveSkillInfo = FMA_RewardItemInfo();
	PendingActiveSkillLevel = 1;
	PendingActiveSkillReplacementDelegate.Unbind();

	ApplyDefaultInputMode();
	FlushPressedKeys();
}

void AMA_PlayerControllerBase::HandleActiveSkillReplaceSlotSelected(int32 SlotIndex)
{
	AMA_CharacterBase* ReplacementPlayer = PendingActiveSkillReplacePlayer.Get();
	UMA_ActiveSkillComponent* ActiveSkillComponent = ReplacementPlayer ? ReplacementPlayer->GetMAActiveSkillComponent() : nullptr;
	if (!ActiveSkillComponent || !PendingActiveSkillClass)
	{
		FinishActiveSkillReplacement(false, INDEX_NONE, nullptr, 1);
		return;
	}

	TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass;
	int32 ReplacedSkillLevel = 1;
	if (!ActiveSkillComponent->EquipSkillWithLevel(SlotIndex, PendingActiveSkillClass, PendingActiveSkillLevel, ReplacedSkillClass, ReplacedSkillLevel))
	{
		FinishActiveSkillReplacement(false, INDEX_NONE, nullptr, 1);
		return;
	}

	FinishActiveSkillReplacement(true, SlotIndex, ReplacedSkillClass, ReplacedSkillLevel);
}

void AMA_PlayerControllerBase::HandleActiveSkillReplaceDeclined()
{
	FinishActiveSkillReplacement(false, INDEX_NONE, nullptr, 1);
}

void AMA_PlayerControllerBase::FinishActiveSkillReplacement(
	bool bAccepted,
	int32 SlotIndex,
	TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass,
	int32 ReplacedSkillLevel)
{
	FMAActiveSkillReplacementFinished CompletionDelegate = PendingActiveSkillReplacementDelegate;

	if (ActiveSkillReplaceWidgetInstance)
	{
		ActiveSkillReplaceWidgetInstance->OnReplaceSlotSelected.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceSlotSelected);
		ActiveSkillReplaceWidgetInstance->OnReplaceDeclined.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleActiveSkillReplaceDeclined);
		ActiveSkillReplaceWidgetInstance->RemoveFromParent();
		ActiveSkillReplaceWidgetInstance = nullptr;
	}

	if (bActiveSkillReplacementPausedGame)
	{
		UGameplayStatics::SetGamePaused(this, false);
		bActiveSkillReplacementPausedGame = false;
	}

	PendingActiveSkillReplacePlayer = nullptr;
	PendingActiveSkillClass = nullptr;
	PendingActiveSkillInfo = FMA_RewardItemInfo();
	PendingActiveSkillLevel = 1;
	PendingActiveSkillReplacementDelegate.Unbind();

	ApplyDefaultInputMode();
	FlushPressedKeys();

	if (CompletionDelegate.IsBound())
	{
		CompletionDelegate.Execute(bAccepted, SlotIndex, ReplacedSkillClass, FMath::Max(1, ReplacedSkillLevel));
	}
}

void AMA_PlayerControllerBase::TogglePauseMenu()
{
	if (ActiveSkillReplaceWidgetInstance && ActiveSkillReplaceWidgetInstance->IsInViewport())
	{
		return;
	}

	if (RunMapWidgetInstance && RunMapWidgetInstance->IsInViewport())
	{
		return;
	}

	if (RunOverviewWidgetInstance && RunOverviewWidgetInstance->IsInViewport())
	{
		CloseRunOverviewWidget();
		return;
	}

	// 이미 열려 있으면 Resume
	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		if (PauseMenuInstance->CloseOptionsIfOpen())
		{
			return;
		}

		PauseMenuInstance->Resume();
		return;
	}

	if (!PauseMenuClass) return;

	PauseMenuInstance = CreateWidget<UMA_PauseMenuWidget>(this, PauseMenuClass);
	if (!PauseMenuInstance) return;

	PauseMenuInstance->AddToViewport(20);
	UGameplayStatics::SetGamePaused(this, true);

	SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(PauseMenuInstance->TakeWidget());
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	SetInputMode(InputMode);
}

void AMA_PlayerControllerBase::ToggleRunOverviewWidget()
{
	if (ActiveSkillReplaceWidgetInstance && ActiveSkillReplaceWidgetInstance->IsInViewport())
	{
		return;
	}

	if (RunMapWidgetInstance && RunMapWidgetInstance->IsInViewport())
	{
		return;
	}

	if (RunOverviewWidgetInstance && RunOverviewWidgetInstance->IsInViewport())
	{
		CloseRunOverviewWidget();
		return;
	}

	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		return;
	}

	if (!RunOverviewWidgetClass)
	{
		return;
	}

	RunOverviewWidgetInstance = CreateWidget<UMA_RunOverviewWidget>(this, RunOverviewWidgetClass);
	if (!RunOverviewWidgetInstance)
	{
		return;
	}

	RunOverviewWidgetInstance->AddToViewport(15);
	RunOverviewWidgetInstance->RefreshRunOverview();

	if (bPauseGameWhenRunOverviewOpen && !UGameplayStatics::IsGamePaused(this))
	{
		UGameplayStatics::SetGamePaused(this, true);
		bRunOverviewPausedGame = true;
	}
	else
	{
		bRunOverviewPausedGame = false;
	}

	SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(RunOverviewWidgetInstance->TakeWidget());
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	SetInputMode(InputMode);
	FlushPressedKeys();
}

void AMA_PlayerControllerBase::CloseRunOverviewWidget()
{
	if (RunOverviewWidgetInstance)
	{
		RunOverviewWidgetInstance->RemoveFromParent();
		RunOverviewWidgetInstance = nullptr;
	}

	if (bRunOverviewPausedGame)
	{
		UGameplayStatics::SetGamePaused(this, false);
		bRunOverviewPausedGame = false;
	}

	ApplyDefaultInputMode();
	FlushPressedKeys();
}

bool AMA_PlayerControllerBase::OpenRunMapWidget()
{
	if (ActiveSkillReplaceWidgetInstance && ActiveSkillReplaceWidgetInstance->IsInViewport())
	{
		return false;
	}

	if (!RunMapWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[PlayerController] RunMapWidgetClass is null."));
		return false;
	}

	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		PauseMenuInstance->Resume();
	}
	if (RunOverviewWidgetInstance && RunOverviewWidgetInstance->IsInViewport())
	{
		CloseRunOverviewWidget();
	}

	if (!RunMapWidgetInstance)
	{
		RunMapWidgetInstance = CreateWidget<UMA_RunMapWidget>(this, RunMapWidgetClass);
		if (!RunMapWidgetInstance)
		{
			return false;
		}
		RunMapWidgetInstance->OnRunMapNodeSelected.AddDynamic(this, &AMA_PlayerControllerBase::HandleRunMapNodeSelected);
		RunMapWidgetInstance->OnRunMapExitAnimationFinished.AddDynamic(this, &AMA_PlayerControllerBase::HandleRunMapExitAnimationFinished);
	}

	RunMapWidgetInstance->InitializeRunMap();
	if (!RunMapWidgetInstance->IsInViewport())
	{
		RunMapWidgetInstance->AddToViewport(150);
	}

	if (!UGameplayStatics::IsGamePaused(this))
	{
		UGameplayStatics::SetGamePaused(this, true);
		bRunMapPausedGame = true;
	}
	else
	{
		bRunMapPausedGame = false;
	}

	SetShowMouseCursor(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(RunMapWidgetInstance->TakeWidget());
	SetInputMode(InputMode);
	FlushPressedKeys();
	UE_LOG(LogTemp, Log, TEXT("[PlayerController] RunMapWidget opened | Class=%s"), *GetNameSafe(RunMapWidgetInstance->GetClass()));
	return true;
}

void AMA_PlayerControllerBase::CloseRunMapWidget()
{
	if (RunMapWidgetInstance)
	{
		RunMapWidgetInstance->OnRunMapNodeSelected.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleRunMapNodeSelected);
		RunMapWidgetInstance->OnRunMapExitAnimationFinished.RemoveDynamic(this, &AMA_PlayerControllerBase::HandleRunMapExitAnimationFinished);
		RunMapWidgetInstance->RemoveFromParent();
		RunMapWidgetInstance = nullptr;
	}

	bPendingRunMapRoomTransition = false;
	PendingRunMapRoomResult = FGeneratedRoomResult();

	if (bRunMapPausedGame)
	{
		UGameplayStatics::SetGamePaused(this, false);
		bRunMapPausedGame = false;
	}

	ApplyDefaultInputMode();
	FlushPressedKeys();
}

void AMA_PlayerControllerBase::HandleRunMapNodeSelected(int32 NodeID)
{
	if (bPendingRunMapRoomTransition)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UMA_RunSubsystem* RunSubsystem = GI ? GI->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	UMA_RoomStreamingSubsystem* StreamingSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UMA_RoomStreamingSubsystem>() : nullptr;
	if (!RunSubsystem || !StreamingSubsystem)
	{
		return;
	}

	FGeneratedRoomResult Result;
	if (!RunSubsystem->TrySelectMapNode(NodeID, Result))
	{
		if (RunMapWidgetInstance)
		{
			RunMapWidgetInstance->RefreshRunMap();
		}
		return;
	}

	PendingRunMapRoomResult = Result;
	bPendingRunMapRoomTransition = true;

	if (RunMapWidgetInstance)
	{
		RunMapWidgetInstance->PlaySelectionExitAnimation(NodeID);
	}
	else
	{
		FinishPendingRunMapNodeSelection();
	}
}

void AMA_PlayerControllerBase::HandleRunMapExitAnimationFinished()
{
	FinishPendingRunMapNodeSelection();
}

void AMA_PlayerControllerBase::FinishPendingRunMapNodeSelection()
{
	if (!bPendingRunMapRoomTransition)
	{
		return;
	}

	const FGeneratedRoomResult Result = PendingRunMapRoomResult;
	bPendingRunMapRoomTransition = false;
	PendingRunMapRoomResult = FGeneratedRoomResult();

	CloseRunMapWidget();

	UMA_RoomStreamingSubsystem* StreamingSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UMA_RoomStreamingSubsystem>() : nullptr;
	if (StreamingSubsystem)
	{
		StreamingSubsystem->ContinueMapSelectionWithRoom(Result);
	}
}
