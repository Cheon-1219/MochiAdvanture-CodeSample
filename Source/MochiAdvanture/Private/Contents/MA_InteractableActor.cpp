#include "Contents/MA_InteractableActor.h"

#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "UI/MA_RewardInfoWidget.h"

AMA_InteractableActor::AMA_InteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	InfoSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InfoSphere"));
	InfoSphere->SetSphereRadius(InfoSphereRadius);
	InfoSphere->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(InfoSphere);

	InfoWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InfoWidgetComp"));
	InfoWidgetComp->SetupAttachment(InfoSphere);
	InfoWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	InfoWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoWidgetComp->SetVisibility(false);
}

void AMA_InteractableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	InfoSphere->SetSphereRadius(InfoSphereRadius);
}

void AMA_InteractableActor::BeginPlay()
{
	Super::BeginPlay();

	InfoSphere->SetSphereRadius(InfoSphereRadius);

	if (InfoWidgetClass)
	{
		InfoWidgetComp->SetWidgetClass(InfoWidgetClass);
		InfoWidgetComp->InitWidget();
		RefreshInfoWidget();
	}

	InfoSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_InteractableActor::OnInfoSphereBeginOverlap);
	InfoSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_InteractableActor::OnInfoSphereEndOverlap);

	RegisterInitialOverlappingPlayer();
}

// ─────────────────────────────────────────────────────────────
//  Widget
// ─────────────────────────────────────────────────────────────

void AMA_InteractableActor::RefreshInfoWidget()
{
	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetRewardInfo(InteractInfo);
		Widget->SetReadyToCollect(true);
	}
}

void AMA_InteractableActor::ShowInfoWidget()
{
	RefreshInfoWidget();
	InfoWidgetComp->SetVisibility(true);
}

void AMA_InteractableActor::HideInfoWidget()
{
	InfoWidgetComp->SetVisibility(false);
}

// ─────────────────────────────────────────────────────────────
//  Overlap / Interact
// ─────────────────────────────────────────────────────────────

void AMA_InteractableActor::OnInfoSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_InteractableActor::OnInfoSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UnregisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_InteractableActor::RegisterInitialOverlappingPlayer()
{
	if (!InfoSphere)
	{
		return;
	}

	InfoSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	InfoSphere->GetOverlappingActors(OverlappingActors, AMA_CharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(Actor)))
		{
			return;
		}
	}
}

bool AMA_InteractableActor::RegisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || !Player->IsLocallyControlled())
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
	ShowInfoWidget();

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		InteractDelegateHandle = PC->OnInteract.AddUObject(this, &AMA_InteractableActor::OnPlayerInteract);
	}

	return true;
}

void AMA_InteractableActor::UnregisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || Player != OverlappingPlayer)
	{
		return;
	}

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		if (InteractDelegateHandle.IsValid())
		{
			PC->OnInteract.Remove(InteractDelegateHandle);
		}
	}

	InteractDelegateHandle.Reset();
	OverlappingPlayer = nullptr;
	HideInfoWidget();
}

void AMA_InteractableActor::OnInteractTriggered_Implementation(AMA_CharacterBase* Player)
{
	OnInteracted(Player);
}

void AMA_InteractableActor::OnPlayerInteract()
{
	if (OverlappingPlayer)
	{
		Execute_OnInteractTriggered(this, OverlappingPlayer);
	}
}
