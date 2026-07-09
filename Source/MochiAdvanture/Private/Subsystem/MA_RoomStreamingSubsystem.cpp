#include "Subsystem/MA_RoomStreamingSubsystem.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameMode/MA_RunGameMode.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Room/MA_RoomAnchor.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Subsystem/MA_BGMSubsystem.h"
#include "UI/MA_ScreenFadeWidget.h"

// ─────────────────────────────────────────────────────────────
//  Subsystem Lifecycle
// ─────────────────────────────────────────────────────────────

void UMA_RoomStreamingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UMA_RoomStreamingSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UMA_RoomStreamingSubsystem::Tick(float DeltaTime)
{
	if (!bTransitionInProgress || StreamingState != ERoomStreamingState::WaitingForAnchor)
	{
		return;
	}

	PollAccumulator += DeltaTime;
	if (PollAccumulator < PollInterval)
	{
		return;
	}

	PollAccumulator = 0.f;
	TryResolveLoadedRoom();
}

TStatId UMA_RoomStreamingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMA_RoomStreamingSubsystem, STATGROUP_Tickables);
}

bool UMA_RoomStreamingSubsystem::IsTickable() const
{
	return true;
}

// ─────────────────────────────────────────────────────────────
//  Public API
// ─────────────────────────────────────────────────────────────

bool UMA_RoomStreamingSubsystem::StartRunAndLoadFirstRoom(int32 Seed)
{
	if (bTransitionInProgress)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RoomStreaming] StartRunAndLoadFirstRoom: 이미 전환 중입니다. 요청이 무시됩니다."));
		return false;
	}

	UGameInstance* GI = GetWorld()->GetGameInstance();
	if (!IsValid(GI))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] StartRunAndLoadFirstRoom: GameInstance가 NULL입니다."));
		return false;
	}

	UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!IsValid(RunSubsystem))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] StartRunAndLoadFirstRoom: RunSubsystem을 찾을 수 없습니다. GameInstance에 Subsystem이 등록되어 있는지 확인하세요."));
		return false;
	}

	RunSubsystem->StartNewRun(Seed);

	FGeneratedRoomResult FirstRoom;
	if (!RunSubsystem->GenerateStartRoom(FirstRoom))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] StartRunAndLoadFirstRoom: 첫 방 생성에 실패했습니다. RoomPoolData와 RoomExitOfferGenerationData를 확인하세요."));
		return false;
	}

	BeginTransition(FirstRoom, /*bIsFirstRoom=*/true);
	return true;
}

bool UMA_RoomStreamingSubsystem::StartMapSelectionTransition(bool bIsFirstRoom)
{
	if (bTransitionInProgress)
	{
		return false;
	}

	BeginMapSelectionTransition(bIsFirstRoom);
	return true;
}

bool UMA_RoomStreamingSubsystem::ContinueMapSelectionWithRoom(const FGeneratedRoomResult& GeneratedRoom)
{
	if (!bTransitionInProgress || StreamingState != ERoomStreamingState::MapSelecting || !bWaitingForMapSelection)
	{
		return false;
	}

	if (GeneratedRoom.Room.GetLevelName().IsNone())
	{
		return false;
	}

	bWaitingForMapSelection = false;
	bPendingFirstRoomSelection = false;
	PendingTransition.GeneratedRoom = GeneratedRoom;

	BlockPlayerInput();

	if (UMA_BGMSubsystem* BGMSub = GetWorld()->GetGameInstance()->GetSubsystem<UMA_BGMSubsystem>())
	{
		BGMSub->HandleTransitionStart(GeneratedRoom.Room.BGM);
	}

	CleanupRoomTransitionActors();
	StartLoadLevel();
	return true;
}

bool UMA_RoomStreamingSubsystem::MoveToNextGeneratedRoom(const FGeneratedRoomResult& GeneratedRoom)
{
	if (bTransitionInProgress)
	{
		return false;
	}

	if (GeneratedRoom.Room.GetLevelName().IsNone())
	{
		return false;
	}

	BeginTransition(GeneratedRoom);
	return true;
}

bool UMA_RoomStreamingSubsystem::IsTransitionInProgress() const
{
	return bTransitionInProgress;
}

// ─────────────────────────────────────────────────────────────
//  Transition Pipeline
//  BeginTransition → FadeOut → LoadLevel → WaitAnchor
//  → MovePlayer → UnloadOld → FadeIn → Finish
// ─────────────────────────────────────────────────────────────

void UMA_RoomStreamingSubsystem::BeginTransition(const FGeneratedRoomResult& GeneratedRoom, bool bIsFirstRoom)
{
	bTransitionInProgress = true;
	StreamingState = ERoomStreamingState::FadingOut;
	PendingTransition.GeneratedRoom = GeneratedRoom;
	PendingTransition.PreviousLevelName = CurrentLoadedLevelName;
	PendingRoomAnchor = nullptr;

	BlockPlayerInput();
	InitializeFadeWidget();

	if (UMA_BGMSubsystem* BGMSub = GetWorld()->GetGameInstance()->GetSubsystem<UMA_BGMSubsystem>())
	{
		BGMSub->HandleTransitionStart(GeneratedRoom.Room.BGM);
	}

	if (AMA_RunGameMode* GM = GetRunGameMode())
	{
		GM->NotifyTransitionStarted(GeneratedRoom.Room.GetLevelName());
	}

	if (IsValid(FadeWidget))
	{
		bIsFirstRoom ? FadeWidget->PlayBlackAnimation() : FadeWidget->PlayFadeOutAnimation();
	}
	else
	{
		NotifyFadeOutFinished();
	}
}

void UMA_RoomStreamingSubsystem::BeginMapSelectionTransition(bool bIsFirstRoom)
{
	bTransitionInProgress = true;
	bWaitingForMapSelection = true;
	bPendingFirstRoomSelection = bIsFirstRoom;
	StreamingState = ERoomStreamingState::FadingOut;
	PendingTransition = FPendingRoomTransition();
	PendingTransition.PreviousLevelName = CurrentLoadedLevelName;
	PendingRoomAnchor = nullptr;

	BlockPlayerInput();
	InitializeFadeWidget();

	if (AMA_RunGameMode* GM = GetRunGameMode())
	{
		GM->NotifyTransitionStarted(NAME_None);
	}

	if (IsValid(FadeWidget))
	{
		bIsFirstRoom ? FadeWidget->PlayBlackAnimation() : FadeWidget->PlayFadeOutAnimation();
	}
	else
	{
		NotifyFadeOutFinished();
	}
}

void UMA_RoomStreamingSubsystem::NotifyFadeOutFinished()
{
	if (!bTransitionInProgress || StreamingState != ERoomStreamingState::FadingOut)
	{
		return;
	}

	if (bWaitingForMapSelection)
	{
		StreamingState = ERoomStreamingState::MapSelecting;

		if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
		{
			if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
			{
				FGeneratedRoomResult AutoSelectedRoom;
				if (RunSubsystem->TryAutoSelectRegionStartMapNode(AutoSelectedRoom))
				{
					if (ContinueMapSelectionWithRoom(AutoSelectedRoom))
					{
						return;
					}

					UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] NotifyFadeOutFinished: 자동 선택된 지역 시작 노드로 전환을 재개할 수 없습니다."));
					bWaitingForMapSelection = false;
					StreamingState = ERoomStreamingState::FadingIn;
					if (IsValid(FadeWidget))
					{
						FadeWidget->PlayFadeInAnimation();
					}
					else
					{
						NotifyFadeInFinished();
					}
					return;
				}
			}
		}

		UnblockPlayerInput();
		if (!OpenRunMapWidget())
		{
			UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] NotifyFadeOutFinished: RunMapWidget을 열 수 없습니다."));
			bWaitingForMapSelection = false;
			StreamingState = ERoomStreamingState::FadingIn;
			if (IsValid(FadeWidget))
			{
				FadeWidget->PlayFadeInAnimation();
			}
			else
			{
				NotifyFadeInFinished();
			}
		}
		return;
	}

	CleanupRoomTransitionActors();
	StartLoadLevel();
}

void UMA_RoomStreamingSubsystem::StartLoadLevel()
{
	StreamingState = ERoomStreamingState::Loading;

	UGameplayStatics::LoadStreamLevel(
		GetWorld(),
		PendingTransition.GeneratedRoom.Room.GetLevelName(),
		true,
		false,
		FLatentActionInfo()
	);

	StreamingState = ERoomStreamingState::WaitingForAnchor;
	PollAccumulator = 0.f;
}

void UMA_RoomStreamingSubsystem::TryResolveLoadedRoom()
{
	const FName LevelName = PendingTransition.GeneratedRoom.Room.GetLevelName();

	ULevelStreaming* StreamingLevel = UGameplayStatics::GetStreamingLevel(GetWorld(), LevelName);
	if (!IsValid(StreamingLevel) || !StreamingLevel->IsLevelVisible())
	{
		return;
	}

	PendingRoomAnchor = FindRoomAnchorInStreamingLevel(LevelName);
	if (!IsValid(PendingRoomAnchor))
	{
		return;
	}

	MovePlayerToRoom();
}

void UMA_RoomStreamingSubsystem::MovePlayerToRoom()
{
	StreamingState = ERoomStreamingState::MovingPlayer;

	ACharacter* PlayerCharacter = GetPlayerCharacter();
	if (!IsValid(PlayerCharacter))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] MovePlayerToRoom: PlayerCharacter를 찾을 수 없습니다. 플레이어가 스폰되었는지 확인하세요."));
		FinishTransition();
		return;
	}

	if (!IsValid(PendingRoomAnchor))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] MovePlayerToRoom: PendingRoomAnchor가 NULL입니다 — 레벨 '%s'에 RoomAnchor 액터가 배치되어 있는지 확인하세요."),
			*PendingTransition.GeneratedRoom.Room.GetLevelName().ToString());
		FinishTransition();
		return;
	}

	// Deprecated: Room environment selection is disabled. Entry point selection no longer uses previous room environment.
	// EMapEnvironment PreviousRoomEnvironment = EMapEnvironment::Any;
	// if (UGameInstance* GI = GetWorld()->GetGameInstance())
	// {
	// 	if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
	// 	{
	// 		PreviousRoomEnvironment = RunSubsystem->GetRunState().CurrentRoomEnvironment;
	// 	}
	// }

	const FTransform EntryTransform = PendingRoomAnchor->GetEntryTransform();

	PlayerCharacter->SetActorLocationAndRotation(
		EntryTransform.GetLocation(),
		EntryTransform.GetRotation()
	);

	if (UCharacterMovementComponent* MoveComp = PlayerCharacter->GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetControlRotation(EntryTransform.GetRotation().Rotator());
	}

	if (AMA_CharacterBase* MAPlayer = Cast<AMA_CharacterBase>(PlayerCharacter))
	{
		MAPlayer->SnapCameraLag();
	}

	CurrentRoomAnchor = PendingRoomAnchor;
	CurrentLoadedLevelName = PendingTransition.GeneratedRoom.Room.GetLevelName();

	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
		{
			RunSubsystem->CommitEnteredRoom(PendingTransition.GeneratedRoom);
			RunSubsystem->ApplySelectedCharacterToPlayer(Cast<AMA_CharacterBase>(PlayerCharacter));
		}
	}

	UnloadPreviousRoom();

	if (AMA_RunGameMode* GM = GetRunGameMode())
	{
		GM->NotifyRoomLoaded(CurrentRoomAnchor);
	}
}

void UMA_RoomStreamingSubsystem::UnloadPreviousRoom()
{
	StreamingState = ERoomStreamingState::UnloadingOldRoom;

	if (!PendingTransition.PreviousLevelName.IsNone()
		&& PendingTransition.PreviousLevelName != CurrentLoadedLevelName)
	{
		UGameplayStatics::UnloadStreamLevel(
			GetWorld(),
			PendingTransition.PreviousLevelName,
			FLatentActionInfo(),
			false
		);
	}

	StreamingState = ERoomStreamingState::FadingIn;

	if (UMA_BGMSubsystem* BGMSub = GetWorld()->GetGameInstance()->GetSubsystem<UMA_BGMSubsystem>())
	{
		BGMSub->HandleFadeIn(PendingTransition.GeneratedRoom.Room.BGM);
	}

	if (IsValid(FadeWidget))
	{
		FadeWidget->PlayFadeInAnimation();
	}
	else
	{
		NotifyFadeInFinished();
	}
}

void UMA_RoomStreamingSubsystem::NotifyFadeInFinished()
{
	if (!bTransitionInProgress || StreamingState != ERoomStreamingState::FadingIn)
	{
		return;
	}

	FinishTransition();
}

void UMA_RoomStreamingSubsystem::FinishTransition()
{
	StreamingState = ERoomStreamingState::Idle;
	bTransitionInProgress = false;
	bWaitingForMapSelection = false;
	bPendingFirstRoomSelection = false;
	PendingRoomAnchor = nullptr;
	PendingTransition = FPendingRoomTransition();

	UnblockPlayerInput();

	if (AMA_RunGameMode* GM = GetRunGameMode())
	{
		GM->NotifyTransitionFinished(CurrentLoadedLevelName);
	}
}

// ─────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────

bool UMA_RoomStreamingSubsystem::InitializeFadeWidget()
{
	if (IsValid(FadeWidget))
	{
		return true;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	if (!IsValid(Settings))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] InitializeFadeWidget: RunSystemSettings를 가져올 수 없습니다. 페이드 없이 전환됩니다."));
		return false;
	}

	if (Settings->FadeWidgetClass.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[RoomStreaming] InitializeFadeWidget: RunSystemSettings에 FadeWidgetClass가 설정되지 않았습니다. 페이드 없이 전환됩니다."));
		return false;
	}

	FadeWidgetClass = Settings->FadeWidgetClass.LoadSynchronous();
	if (!FadeWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] InitializeFadeWidget: FadeWidgetClass 로드 실패. 에셋 경로를 확인하세요."));
		return false;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	FadeWidget = CreateWidget<UMA_ScreenFadeWidget>(World, FadeWidgetClass);
	if (!IsValid(FadeWidget))
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] InitializeFadeWidget: FadeWidget 위젯 생성 실패."));
		return false;
	}

	FadeWidget->AddToViewport(100);
	FadeWidget->OnFadeOutFinished.AddDynamic(this, &UMA_RoomStreamingSubsystem::NotifyFadeOutFinished);
	FadeWidget->OnFadeInFinished.AddDynamic(this, &UMA_RoomStreamingSubsystem::NotifyFadeInFinished);

	return true;
}

void UMA_RoomStreamingSubsystem::CleanupRoomTransitionActors() const
{
	TSet<TObjectPtr<ULevel>> CleanedLevels;

	auto CleanupLevel = [&CleanedLevels](ULevel* Level)
	{
		if (!IsValid(Level) || CleanedLevels.Contains(Level))
		{
			return;
		}

		CleanedLevels.Add(Level);

		TArray<TWeakObjectPtr<AActor>> CleanupTargets;
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor))
			{
				continue;
			}
			if (Actor->GetClass()->ImplementsInterface(UMA_RoomTransitionCleanupInterface::StaticClass()))
			{
				CleanupTargets.Add(Actor);
			}
		}

		for (const TWeakObjectPtr<AActor>& ActorPtr : CleanupTargets)
		{
			AActor* Actor = ActorPtr.Get();
			if (IsValid(Actor))
			{
				IMA_RoomTransitionCleanupInterface::Execute_HandleRoomTransitionCleanup(Actor);
			}
		}
	};

	// GetAllActorsWithInterface는 스트리밍 레벨 액터를 타이밍에 따라 누락할 수 있다.
	// CurrentRoomAnchor(= 지금 떠나는 방)와 동일한 레벨을 직접 순회한다.
	if (IsValid(CurrentRoomAnchor))
	{
		CleanupLevel(CurrentRoomAnchor->GetLevel());
	}

	// SpawnActor로 생성된 액터는 스트리밍 레벨이 아닌 퍼시스턴트 레벨에 배치된다.
	// 현재 방에서 스폰된 액터들도 정리하기 위해 퍼시스턴트 레벨도 순회한다.
	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		CleanupLevel(World->PersistentLevel);
	}
}

AMA_RoomAnchor* UMA_RoomStreamingSubsystem::FindRoomAnchorInStreamingLevel(FName StreamingLevelName) const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	ULevelStreaming* StreamingLevel = UGameplayStatics::GetStreamingLevel(World, StreamingLevelName);
	if (!IsValid(StreamingLevel))
	{
		return nullptr;
	}

	ULevel* LoadedLevel = StreamingLevel->GetLoadedLevel();
	if (!IsValid(LoadedLevel))
	{
		return nullptr;
	}

	for (AActor* Actor : LoadedLevel->Actors)
	{
		if (AMA_RoomAnchor* Anchor = Cast<AMA_RoomAnchor>(Actor))
		{
			return Anchor;
		}
	}

	UE_LOG(LogTemp, Error, TEXT("[RoomStreaming] FindRoomAnchorInStreamingLevel: 레벨 '%s'에서 RoomAnchor 액터를 찾을 수 없습니다. 레벨에 AMA_RoomAnchor를 배치하세요."), *StreamingLevelName.ToString());
	return nullptr;
}

void UMA_RoomStreamingSubsystem::BlockPlayerInput() const
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->DisableInput(PC);
	}
}

void UMA_RoomStreamingSubsystem::UnblockPlayerInput() const
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->EnableInput(PC);
	}
}

AMA_CharacterBase* UMA_RoomStreamingSubsystem::GetPlayerCharacter() const
{
	return Cast<AMA_CharacterBase>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
}

AMA_RunGameMode* UMA_RoomStreamingSubsystem::GetRunGameMode() const
{
	return Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode());
}

bool UMA_RoomStreamingSubsystem::OpenRunMapWidget() const
{
	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		return PC->OpenRunMapWidget();
	}
	return false;
}
