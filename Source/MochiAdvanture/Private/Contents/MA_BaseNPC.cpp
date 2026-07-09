#include "Contents/MA_BaseNPC.h"

#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/MA_CharacterBase.h"
#include "UI/MA_BaseNPCWidget.h"
#include "UI/MA_SimpleTextWidget.h"

AMA_BaseNPC::AMA_BaseNPC()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	SetRootComponent(InteractSphere);
	InteractSphere->SetSphereRadius(200.f);
	InteractSphere->SetCollisionProfileName(TEXT("Trigger"));

	InfoWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InfoWidgetComp"));
	InfoWidgetComp->SetupAttachment(InteractSphere);
	InfoWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	InfoWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoWidgetComp->SetVisibility(false);
}

void AMA_BaseNPC::BeginPlay()
{
	Super::BeginPlay();

	InteractCCTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantRotate.Shop"));

	if (InfoWidgetClass)
	{
		InfoWidgetComp->SetWidgetClass(InfoWidgetClass);
		InfoWidgetComp->InitWidget();
	}

	ResetNPCDialogue();

	InteractSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_BaseNPC::OnSphereBeginOverlap);
	InteractSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_BaseNPC::OnSphereEndOverlap);
	RegisterInitialOverlappingPlayer();
}

void AMA_BaseNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (OverlappingPlayer)
	{
		if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(OverlappingPlayer->GetController()))
		{
			PC->OnInteract.Remove(InteractHandle);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AMA_BaseNPC::HandleRoomTransitionCleanup_Implementation()
{
	if (NPCWidget && NPCWidget->IsInViewport())
	{
		CloseNPC(false);
	}
	HideInfoWidget();
	Destroy();
}

// ─────────────────────────────────────────────────────────────
//  Overlap / Interact
// ─────────────────────────────────────────────────────────────

void AMA_BaseNPC::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (bNPCActorDisabled)
	{
		return;
	}

	AMA_CharacterBase* Player = Cast<AMA_CharacterBase>(OtherActor);
	RegisterOverlappingPlayer(Player);
}

void AMA_BaseNPC::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UnregisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_BaseNPC::RegisterInitialOverlappingPlayer()
{
	if (!InteractSphere)
	{
		return;
	}

	InteractSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	InteractSphere->GetOverlappingActors(OverlappingActors, AMA_CharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(Actor)))
		{
			return;
		}
	}
}

bool AMA_BaseNPC::RegisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (bNPCActorDisabled || !Player || !Player->IsLocallyControlled())
	{
		return false;
	}

	if (Player == OverlappingPlayer)
	{
		return true;
	}

	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}

	OverlappingPlayer = Player;
	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		InteractHandle = PC->OnInteract.AddUObject(this, &AMA_BaseNPC::OnPlayerInteract);
	}

	ShowInfoWidget();
	return true;
}

void AMA_BaseNPC::UnregisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || Player != OverlappingPlayer)
	{
		return;
	}

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		if (InteractHandle.IsValid())
		{
			PC->OnInteract.Remove(InteractHandle);
		}
	}

	InteractHandle.Reset();
	HideInfoWidget();
	// CloseNPC(false);
	OverlappingPlayer = nullptr;
}

void AMA_BaseNPC::OnPlayerInteract()
{
	if (bNPCActorDisabled)
	{
		return;
	}

	if (NPCWidget && NPCWidget->IsInViewport())
	{
		CloseNPC();
	}
	else
	{
		OpenNPC();
	}
}

// ─────────────────────────────────────────────────────────────
//  NPC Open / Close
// ─────────────────────────────────────────────────────────────

TArray<FMA_NPCChoice> AMA_BaseNPC::GetNPCChoices_Implementation()
{
	TArray<FMA_NPCChoice> Result;
	if (const FMA_NPCDialogueNode* CurrentNode = FindDialogueNode(CurrentNodeId))
	{
		Result = CurrentNode->Choices;
	}

	for (int32 Index = 0; Index < Result.Num(); ++Index)
	{
		Result[Index].bEnabled = CanUseNPCChoice(Result[Index].ChoiceId, Index);
	}
	return Result;
}

bool AMA_BaseNPC::CanUseNPCChoice(FName ChoiceId, int32 ChoiceIndex) const
{
	(void)ChoiceId;

	if (const FMA_NPCDialogueNode* CurrentNode = FindDialogueNode(CurrentNodeId))
	{
		return CurrentNode->Choices.IsValidIndex(ChoiceIndex) && CurrentNode->Choices[ChoiceIndex].bEnabled;
	}

	return false;
}

void AMA_BaseNPC::HandleNPCChoiceSelected_Implementation(FName ChoiceId, int32 ChoiceIndex)
{
	(void)ChoiceId;

	const TArray<FMA_NPCChoice>* SourceChoices = nullptr;
	if (const FMA_NPCDialogueNode* CurrentNode = FindDialogueNode(CurrentNodeId))
	{
		SourceChoices = &CurrentNode->Choices;
	}

	if (SourceChoices && SourceChoices->IsValidIndex(ChoiceIndex))
	{
		const FMA_NPCChoice& Choice = (*SourceChoices)[ChoiceIndex];
		if (!Choice.NextNodeId.IsNone())
		{
			SetCurrentDialogueNode(Choice.NextNodeId);
		}
	}
}

void AMA_BaseNPC::OnNPCWidgetOpened_Implementation()
{
}

FText AMA_BaseNPC::GetNPCBodyText_Implementation() const
{
	if (const FMA_NPCDialogueNode* CurrentNode = FindDialogueNode(CurrentNodeId))
	{
		return CurrentNode->BodyText;
	}

	return NPCDescription;
}

bool AMA_BaseNPC::SetCurrentDialogueNode(FName NodeId)
{
	if (FindDialogueNode(NodeId))
	{
		CurrentNodeId = NodeId;
		return true;
	}

	return false;
}

void AMA_BaseNPC::ResetNPCDialogue()
{
	if (!SetCurrentDialogueNode(StartNodeId))
	{
		CurrentNodeId = NAME_None;
	}
}

const FMA_NPCDialogueNode* AMA_BaseNPC::FindDialogueNode(FName NodeId) const
{
	if (NodeId.IsNone())
	{
		return nullptr;
	}

	for (const FMA_NPCDialogueNode& Node : DialogueNodes)
	{
		if (Node.NodeId == NodeId)
		{
			return &Node;
		}
	}

	return nullptr;
}

void AMA_BaseNPC::OpenNPC()
{
	if (!NPCWidgetClass) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) return;

	if (!NPCWidget)
	{
		NPCWidget = CreateWidget<UMA_BaseNPCWidget>(PC, NPCWidgetClass);
		if (!NPCWidget) return;
		NPCWidget->InitializeWidget(this);
	}

	if (!FindDialogueNode(CurrentNodeId))
	{
		ResetNPCDialogue();
	}

	OnNPCWidgetOpened();
	NPCWidget->AddToViewport(100);
	HideInfoWidget();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(NPCWidget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->FlushPressedKeys();

	InteractingPlayer = OverlappingPlayer ? OverlappingPlayer.Get() : Cast<AMA_CharacterBase>(PC->GetPawn());
	if (InteractingPlayer)
	{
		InteractingPlayer->AddRuntimeTag(InteractCCTag);
	}
}

void AMA_BaseNPC::CloseNPC(bool bShowInteractWidget)
{
	if (NPCWidget && NPCWidget->IsInViewport())
	{
		NPCWidget->RemoveFromParent();
	}

	if (InteractingPlayer)
	{
		InteractingPlayer->RemoveRuntimeTag(InteractCCTag);
		InteractingPlayer = nullptr;
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (AMA_PlayerControllerBase* MAPlayerController = Cast<AMA_PlayerControllerBase>(PC))
		{
			MAPlayerController->ApplyDefaultInputMode();
		}
		else
		{
			PC->SetShowMouseCursor(true);
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			PC->SetInputMode(InputMode);
		}
		PC->FlushPressedKeys();
	}

	if (bShowInteractWidget && OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

// ─────────────────────────────────────────────────────────────
//  Info Widget
// ─────────────────────────────────────────────────────────────

void AMA_BaseNPC::ShowInfoWidget()
{
	if (!bNPCActorDisabled && InfoWidgetClass)
	{
		InfoWidgetComp->SetVisibility(true);
	}
}

void AMA_BaseNPC::HideInfoWidget()
{
	InfoWidgetComp->SetVisibility(false);
}

void AMA_BaseNPC::DisableNPCActor()
{
	if (bNPCActorDisabled)
	{
		return;
	}

	bNPCActorDisabled = true;
	HideInfoWidget();

	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (InteractSphere)
	{
		InteractSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		InteractSphere->SetGenerateOverlapEvents(false);
	}
}
