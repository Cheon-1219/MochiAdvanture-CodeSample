#include "Room/MA_LuckyTreasureChestActor.h"

#include "AI/MA_AICharacterBase.h"
#include "AI/MA_TelegraphActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Contents/MA_SoulPickup.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/DamageType.h"
#include "GameMode/MA_RunGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Player/MA_CharacterBase.h"
#include "Room/MA_RoomRewardActor.h"
#include "TimerManager.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_EffectFunctionLibrary.h"

namespace
{
FString GetLuckyChestOutcomeTypeDisplayName(EMA_LuckyTreasureChestOutcomeType Type)
{
	const UEnum* OutcomeTypeEnum = StaticEnum<EMA_LuckyTreasureChestOutcomeType>();
	return OutcomeTypeEnum
		? OutcomeTypeEnum->GetNameStringByValue(static_cast<int64>(Type))
		: TEXT("Unknown");
}

void RefreshLuckyChestOutcomeDisplayTitles(
	TArray<FMA_LuckyTreasureChestOutcomeTypeWeight>& TypeWeights,
	TArray<FMA_LuckyTreasureChestOutcome>& Outcomes,
	FMA_LuckyTreasureChestOutcome& FallbackOutcome)
{
	for (FMA_LuckyTreasureChestOutcomeTypeWeight& TypeWeight : TypeWeights)
	{
		TypeWeight.DisplayTitle = FString::Printf(
			TEXT("%s / Weight %.2f"),
			*GetLuckyChestOutcomeTypeDisplayName(TypeWeight.Type),
			TypeWeight.Weight
		);
	}

	for (FMA_LuckyTreasureChestOutcome& Outcome : Outcomes)
	{
		Outcome.DisplayTitle = FString::Printf(
			TEXT("%s / Weight %.2f"),
			*GetLuckyChestOutcomeTypeDisplayName(Outcome.Type),
			Outcome.Weight
		);
	}

	FallbackOutcome.DisplayTitle = FString::Printf(
		TEXT("%s / Weight %.2f"),
		*GetLuckyChestOutcomeTypeDisplayName(FallbackOutcome.Type),
		FallbackOutcome.Weight
	);
}

bool NiagaraSystemHasFloatParameter(UNiagaraSystem* NiagaraSystem, FName ParameterName)
{
	if (!NiagaraSystem)
	{
		return false;
	}

	TArray<FNiagaraVariable> ExposedParams;
	NiagaraSystem->GetExposedParameters().GetParameters(ExposedParams);
	return ExposedParams.ContainsByPredicate([ParameterName](const FNiagaraVariable& Var)
	{
		const FString Name = Var.GetName().ToString();
		return Name == ParameterName.ToString()
			|| Name == FString::Printf(TEXT("User.%s"), *ParameterName.ToString());
	});
}

float GetNiagaraFloatScale(const FVector& Scale)
{
	return FMath::Max3(Scale.X, Scale.Y, Scale.Z);
}
}

AMA_LuckyTreasureChestActor::AMA_LuckyTreasureChestActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	SetRootComponent(InteractionSphere);
	InteractionSphere->SetSphereRadius(InteractionRadius);
	InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));

	ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
	ChestMesh->SetupAttachment(InteractionSphere);
	ChestMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	InfoWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InfoWidgetComp"));
	InfoWidgetComp->SetupAttachment(InteractionSphere);
	InfoWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	InfoWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoWidgetComp->SetVisibility(false);

	FallbackOutcome.Type = EMA_LuckyTreasureChestOutcomeType::Empty;
	FallbackOutcome.Weight = 1.f;
	RefreshLuckyChestOutcomeDisplayTitles(OutcomeTypeWeights, Outcomes, FallbackOutcome);
}

void AMA_LuckyTreasureChestActor::BeginPlay()
{
	Super::BeginPlay();

	InteractionSphere->SetSphereRadius(InteractionRadius);
	InitializeWarningDynamicMaterials();
	WarningBaseScale = GetActorScale3D();
	InteractionSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_LuckyTreasureChestActor::OnInteractionSphereBeginOverlap);
	InteractionSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_LuckyTreasureChestActor::OnInteractionSphereEndOverlap);

	if (InfoWidgetClass)
	{
		InfoWidgetComp->SetWidgetClass(InfoWidgetClass);
		InfoWidgetComp->InitWidget();

		if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
		{
			Widget->SetRewardInfo(ChestInfo);
			Widget->SetReadyToCollect(true);
		}
	}

	if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->RegisterLuckyTreasureChest(this);
	}

	if (bStartInteractableForDebug)
	{
		SetInteractionEnabled(true);
		return;
	}

	if (bInteractionEnabled)
	{
		RegisterInitialOverlappingPlayer();
	}
}

void AMA_LuckyTreasureChestActor::PostLoad()
{
	Super::PostLoad();
	RefreshLuckyChestOutcomeDisplayTitles(OutcomeTypeWeights, Outcomes, FallbackOutcome);
}

void AMA_LuckyTreasureChestActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateExplosionWarningEffect(DeltaTime);

	if (!bWarningEffectActive)
	{
		SetActorTickEnabled(false);
	}
}

void AMA_LuckyTreasureChestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	DestroyExplosionTelegraph();
	StopExplosionWarningEffect(true);
	CleanupPlayerInteraction();
	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void AMA_LuckyTreasureChestActor::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshLuckyChestOutcomeDisplayTitles(OutcomeTypeWeights, Outcomes, FallbackOutcome);
}
#endif

void AMA_LuckyTreasureChestActor::HandleRoomTransitionCleanup_Implementation()
{
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	DestroyExplosionTelegraph();
	StopExplosionWarningEffect(true);
	CleanupPlayerInteraction();

	if (IsValid(SpawnedRewardActor))
	{
		SpawnedRewardActor->Destroy();
		SpawnedRewardActor = nullptr;
	}

	Destroy();
}

void AMA_LuckyTreasureChestActor::SetInteractionEnabled(bool bEnabled)
{
	if (bResolved || bOpened)
	{
		bInteractionEnabled = false;
		HideInfoWidget();
		return;
	}

	const bool bWasInteractionEnabled = bInteractionEnabled;
	bInteractionEnabled = bEnabled;
	if (!bInteractionEnabled)
	{
		CleanupPlayerInteraction();
		return;
	}

	if (!bWasInteractionEnabled)
	{
		OnChestInteractionEnabled();
	}

	RegisterInitialOverlappingPlayer();
	if (OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

void AMA_LuckyTreasureChestActor::OnInteractTriggered_Implementation(AMA_CharacterBase* Player)
{
	OpenChest(Player);
}

void AMA_LuckyTreasureChestActor::OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_LuckyTreasureChestActor::OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UnregisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_LuckyTreasureChestActor::RegisterInitialOverlappingPlayer()
{
	if (!InteractionSphere || !bInteractionEnabled)
	{
		return;
	}

	InteractionSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	InteractionSphere->GetOverlappingActors(OverlappingActors, AMA_CharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(Actor)))
		{
			return;
		}
	}
}

bool AMA_LuckyTreasureChestActor::RegisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!bInteractionEnabled || bOpened || bResolved || !Player || !Player->IsLocallyControlled())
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
		InteractDelegateHandle = PC->OnInteract.AddUObject(this, &AMA_LuckyTreasureChestActor::OnPlayerInteract);
	}

	return true;
}

void AMA_LuckyTreasureChestActor::UnregisterOverlappingPlayer(AMA_CharacterBase* Player)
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

void AMA_LuckyTreasureChestActor::OnPlayerInteract()
{
	if (OverlappingPlayer)
	{
		Execute_OnInteractTriggered(this, OverlappingPlayer);
	}
}

void AMA_LuckyTreasureChestActor::ShowInfoWidget()
{
	if (!InfoWidgetClass || !bInteractionEnabled || bOpened || bResolved)
	{
		return;
	}

	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetReadyToCollect(true);
	}

	InfoWidgetComp->SetVisibility(true);
}

void AMA_LuckyTreasureChestActor::HideInfoWidget()
{
	if (InfoWidgetComp)
	{
		InfoWidgetComp->SetVisibility(false);
	}
}

void AMA_LuckyTreasureChestActor::OpenChest(AMA_CharacterBase* Player)
{
	if (!bInteractionEnabled || bOpened || bResolved || !Player)
	{
		return;
	}

	bOpened = true;
	bInteractionEnabled = false;
	CleanupPlayerInteraction();
	InteractionSphere->SetGenerateOverlapEvents(false);

	PendingOutcome = PickOutcome();
	PendingOutcomePlayer = Player;
	bOutcomeReady = true;
	bOutcomeRevealed = false;
	OnChestOpened(Player);
}

bool AMA_LuckyTreasureChestActor::RevealChestOutcome()
{
	if (!bOpened || bResolved || bOutcomeRevealed)
	{
		return false;
	}

	if (!bOutcomeReady)
	{
		PendingOutcome = PickOutcome();
		bOutcomeReady = true;
	}

	bOutcomeRevealed = true;
	ResolveOutcome(PendingOutcome, PendingOutcomePlayer);
	return true;
}

const FMA_LuckyTreasureChestOutcome& AMA_LuckyTreasureChestActor::PickOutcome() const
{
	EMA_LuckyTreasureChestOutcomeType PickedType = EMA_LuckyTreasureChestOutcomeType::Empty;
	if (PickOutcomeType(PickedType))
	{
		return PickOutcomeForType(PickedType);
	}

	return PickFlatOutcome();
}

bool AMA_LuckyTreasureChestActor::PickOutcomeType(EMA_LuckyTreasureChestOutcomeType& OutType) const
{
	float TotalWeight = 0.f;
	for (const FMA_LuckyTreasureChestOutcomeTypeWeight& TypeWeight : OutcomeTypeWeights)
	{
		TotalWeight += FMath::Max(0.f, TypeWeight.Weight);
	}

	if (TotalWeight <= 0.f)
	{
		return false;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (const FMA_LuckyTreasureChestOutcomeTypeWeight& TypeWeight : OutcomeTypeWeights)
	{
		Roll -= FMath::Max(0.f, TypeWeight.Weight);
		if (Roll <= 0.f)
		{
			OutType = TypeWeight.Type;
			return true;
		}
	}

	OutType = OutcomeTypeWeights.Last().Type;
	return true;
}

const FMA_LuckyTreasureChestOutcome& AMA_LuckyTreasureChestActor::PickOutcomeForType(EMA_LuckyTreasureChestOutcomeType Type) const
{
	float TotalWeight = 0.f;
	for (const FMA_LuckyTreasureChestOutcome& Outcome : Outcomes)
	{
		if (Outcome.Type == Type)
		{
			TotalWeight += FMath::Max(0.f, Outcome.Weight);
		}
	}

	if (TotalWeight <= 0.f)
	{
		return FallbackOutcome;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (const FMA_LuckyTreasureChestOutcome& Outcome : Outcomes)
	{
		if (Outcome.Type != Type)
		{
			continue;
		}

		Roll -= FMath::Max(0.f, Outcome.Weight);
		if (Roll <= 0.f)
		{
			return Outcome;
		}
	}

	return FallbackOutcome;
}

const FMA_LuckyTreasureChestOutcome& AMA_LuckyTreasureChestActor::PickFlatOutcome() const
{
	float TotalWeight = 0.f;
	for (const FMA_LuckyTreasureChestOutcome& Outcome : Outcomes)
	{
		TotalWeight += FMath::Max(0.f, Outcome.Weight);
	}

	if (TotalWeight <= 0.f)
	{
		return FallbackOutcome;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (const FMA_LuckyTreasureChestOutcome& Outcome : Outcomes)
	{
		Roll -= FMath::Max(0.f, Outcome.Weight);
		if (Roll <= 0.f)
		{
			return Outcome;
		}
	}

	return Outcomes.Last();
}

void AMA_LuckyTreasureChestActor::ResolveOutcome(const FMA_LuckyTreasureChestOutcome& Outcome, AMA_CharacterBase* Player)
{
	switch (Outcome.Type)
	{
	case EMA_LuckyTreasureChestOutcomeType::Soul:
		SpawnSoulOutcome(Outcome);
		ResolveChest();
		break;
	case EMA_LuckyTreasureChestOutcomeType::RewardActor:
		SpawnRewardOutcome(Outcome);
		break;
	case EMA_LuckyTreasureChestOutcomeType::Token:
		SpawnTokenOutcome(Outcome);
		break;
	case EMA_LuckyTreasureChestOutcomeType::EnemyTrap:
		SpawnEnemyTrapOutcome(Outcome);
		break;
	case EMA_LuckyTreasureChestOutcomeType::ExplosionTrap:
		StartExplosionTrapOutcome(Outcome, Player);
		break;
	case EMA_LuckyTreasureChestOutcomeType::Empty:
	default:
		ResolveChest();
		break;
	}
}

void AMA_LuckyTreasureChestActor::SpawnSoulOutcome(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || !Outcome.SoulPickupClass)
	{
		return;
	}

	const int32 PickupCount = FMath::RandRange(
		Outcome.SoulPickupCountMin,
		FMath::Max(Outcome.SoulPickupCountMin, Outcome.SoulPickupCountMax)
	);
	if (PickupCount <= 0)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 Index = 0; Index < PickupCount; ++Index)
	{
		const int32 SoulAmount = FMath::RandRange(
			Outcome.SoulAmountPerPickupMin,
			FMath::Max(Outcome.SoulAmountPerPickupMin, Outcome.SoulAmountPerPickupMax)
		);
		if (SoulAmount <= 0)
		{
			continue;
		}

		const FVector SpawnLocation = GetActorLocation() + FVector(0.f, 0.f, Outcome.SoulSpawnZOffset);
		AMA_SoulPickup* Soul = World->SpawnActor<AMA_SoulPickup>(
			Outcome.SoulPickupClass,
			SpawnLocation,
			FRotator::ZeroRotator,
			SpawnParams
		);

		if (!IsValid(Soul))
		{
			continue;
		}

		Soul->SetSoulAmount(SoulAmount);
		const float MinDistance = FMath::Max(0.f, Outcome.SoulBurstDistanceMin);
		const float MaxDistance = FMath::Max(MinDistance, Outcome.SoulBurstDistanceMax);
		const float DistanceAlpha = FMath::FRand();
		const float BurstDistance = FMath::Lerp(MinDistance, MaxDistance, DistanceAlpha);
		const float MinDuration = FMath::Max(0.f, Outcome.SoulBurstDurationMin);
		const float MaxDuration = FMath::Max(MinDuration, Outcome.SoulBurstDurationMax);
		const float BurstDuration = FMath::Lerp(MinDuration, MaxDuration, DistanceAlpha);
		const float BurstAngle = FMath::FRandRange(0.f, 2.f * PI);
		const FVector2D BurstDirection2D(FMath::Cos(BurstAngle), FMath::Sin(BurstAngle));
		const FVector BurstOffset = FVector(BurstDirection2D.X, BurstDirection2D.Y, 0.f) * BurstDistance;
		Soul->LaunchBurstThenAttract(BurstOffset, BurstDuration, Outcome.SoulAttractDelay);
	}
}

void AMA_LuckyTreasureChestActor::SpawnRewardOutcome(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	const FTransform SpawnTransform = Outcome.RewardSpawnOffset * GetActorTransform();
	SpawnedRewardActor = UMA_EffectFunctionLibrary::SpawnAvailableReward(this, Outcome.RewardRarity, SpawnTransform);

	if (!IsValid(SpawnedRewardActor))
	{
		ResolveChest();
		return;
	}

	SpawnedRewardActor->SetReadyImmediately();
	SpawnedRewardActor->OnRewardActorCollected.AddDynamic(this, &AMA_LuckyTreasureChestActor::HandleSpawnedRewardCollected);
}

void AMA_LuckyTreasureChestActor::SpawnTokenOutcome(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	TArray<TSubclassOf<AMA_RoomRewardActor>> ValidRewardActorClasses;
	for (const TSubclassOf<AMA_RoomRewardActor>& RewardActorClass : Outcome.RewardActorClasses)
	{
		if (RewardActorClass)
		{
			ValidRewardActorClasses.Add(RewardActorClass);
		}
	}

	if (ValidRewardActorClasses.IsEmpty())
	{
		ResolveChest();
		return;
	}

	const int32 ClassIndex = FMath::RandRange(0, ValidRewardActorClasses.Num() - 1);
	TSubclassOf<AMA_RoomRewardActor> RewardActorClass = ValidRewardActorClasses[ClassIndex];
	const FTransform SpawnTransform = Outcome.RewardSpawnOffset * GetActorTransform();
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	SpawnedRewardActor = GetWorld()->SpawnActor<AMA_RoomRewardActor>(
		RewardActorClass,
		SpawnTransform,
		SpawnParams
	);

	if (!IsValid(SpawnedRewardActor))
	{
		ResolveChest();
		return;
	}

	SpawnedRewardActor->SetReadyImmediately();
	SpawnedRewardActor->OnRewardActorCollected.AddDynamic(this, &AMA_LuckyTreasureChestActor::HandleSpawnedRewardCollected);
}

void AMA_LuckyTreasureChestActor::SpawnEnemyTrapOutcome(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	PendingTrapEnemies.Reset();
	if (Outcome.EnemyClasses.IsEmpty() || Outcome.EnemyCount <= 0)
	{
		ResolveChest();
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		ResolveChest();
		return;
	}

	for (int32 Index = 0; Index < Outcome.EnemyCount; ++Index)
	{
		const int32 ClassIndex = FMath::RandRange(0, Outcome.EnemyClasses.Num() - 1);
		TSubclassOf<AMA_AICharacterBase> EnemyClass = Outcome.EnemyClasses[ClassIndex];
		if (!EnemyClass)
		{
			continue;
		}

		const FVector2D Offset2D = FMath::RandPointInCircle(Outcome.EnemySpawnRadius);
		const FVector SpawnLocation = GetActorLocation() + FVector(Offset2D.X, Offset2D.Y, 0.f);
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AMA_AICharacterBase* SpawnedAI = World->SpawnActor<AMA_AICharacterBase>(
			EnemyClass,
			SpawnLocation,
			GetActorRotation(),
			SpawnParams
		);

		if (IsValid(SpawnedAI))
		{
			SpawnedAI->SetSoulDropRange(0, 0);
			SpawnedAI->SetExperienceReward(0);
			SpawnedAI->SetLuckyChestDropEnabled(false);
			SpawnedAI->OnAIDied.AddDynamic(this, &AMA_LuckyTreasureChestActor::HandleTrapEnemyDied);
			SpawnedAI->OnDestroyed.AddDynamic(this, &AMA_LuckyTreasureChestActor::HandleTrapEnemyDestroyed);
			PendingTrapEnemies.Add(SpawnedAI);
		}
	}

	if (PendingTrapEnemies.IsEmpty())
	{
		ResolveChest();
	}
}

void AMA_LuckyTreasureChestActor::StartExplosionTrapOutcome(const FMA_LuckyTreasureChestOutcome& Outcome, AMA_CharacterBase* Player)
{
	ActiveExplosionOutcome = Outcome;
	if (Player)
	{
		SetInstigator(Player);
	}

	if (Outcome.ExplosionDelay <= 0.f)
	{
		Explode();
		return;
	}

	StartExplosionWarningEffect(Outcome);
	if (AMA_TelegraphActor* Telegraph = SpawnExplosionTelegraph(Outcome))
	{
		Telegraph->StartFillProgress(Outcome.ExplosionDelay);
	}

	GetWorldTimerManager().SetTimer(
		ExplosionTimerHandle,
		this,
		&AMA_LuckyTreasureChestActor::Explode,
		Outcome.ExplosionDelay,
		false
	);
}

void AMA_LuckyTreasureChestActor::Explode()
{
	GetWorldTimerManager().ClearTimer(ExplosionTimerHandle);
	StopExplosionWarningEffect(false);
	DestroyExplosionTelegraph();

	ApplyExplosionDamage(ActiveExplosionOutcome);

	if (ActiveExplosionOutcome.ExplosionVFX)
	{
		const bool bHasScaleParameter = NiagaraSystemHasFloatParameter(ActiveExplosionOutcome.ExplosionVFX, FName("Scale"));
		UNiagaraComponent* ExplosionVFXComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			ActiveExplosionOutcome.ExplosionVFX,
			GetActorLocation(),
			FRotator::ZeroRotator,
			bHasScaleParameter ? FVector::OneVector : ActiveExplosionOutcome.ExplosionVFXScale,
			true,
			false,
			ENCPoolMethod::AutoRelease
		);

		if (ExplosionVFXComp)
		{
			if (bHasScaleParameter)
			{
				ExplosionVFXComp->SetVariableFloat(FName("Scale"), GetNiagaraFloatScale(ActiveExplosionOutcome.ExplosionVFXScale));
			}
			ExplosionVFXComp->Activate(true);
		}
	}

	if (ActiveExplosionOutcome.ExplosionSFX)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ActiveExplosionOutcome.ExplosionSFX, GetActorLocation());
	}

	if (ActiveExplosionOutcome.ExplosionCameraShakeClass)
	{
		UGameplayStatics::PlayWorldCameraShake(
			GetWorld(),
			ActiveExplosionOutcome.ExplosionCameraShakeClass,
			GetActorLocation(),
			ActiveExplosionOutcome.ShakeInnerRadius,
			ActiveExplosionOutcome.ShakeOuterRadius,
			1.f,
			false
		);
	}

	ResolveChest();
}

void AMA_LuckyTreasureChestActor::StartExplosionWarningEffect(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	if (Outcome.ExplosionDelay <= 0.f)
	{
		return;
	}

	InitializeWarningDynamicMaterials();
	WarningBaseScale = GetActorScale3D();
	WarningDuration = Outcome.ExplosionDelay;
	WarningElapsed = 0.f;
	bWarningEffectActive = true;
	SetActorTickEnabled(true);
}

void AMA_LuckyTreasureChestActor::StopExplosionWarningEffect(bool bResetScale)
{
	bWarningEffectActive = false;
	WarningElapsed = 0.f;

	if (!bResetScale)
	{
		return;
	}

	SetActorScale3D(WarningBaseScale);
	for (UMaterialInstanceDynamic* DynamicMaterial : WarningDynamicMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetScalarParameterValue(ActiveExplosionOutcome.WarningAlphaParameterName, ActiveExplosionOutcome.WarningStartAlpha);
		}
	}
}

void AMA_LuckyTreasureChestActor::UpdateExplosionWarningEffect(float DeltaTime)
{
	if (!bWarningEffectActive)
	{
		return;
	}

	WarningElapsed += DeltaTime;
	const float Alpha = WarningDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp(WarningElapsed / WarningDuration, 0.f, 1.f)
		: 1.f;

	SetActorScale3D(FMath::Lerp(WarningBaseScale, WarningBaseScale * ActiveExplosionOutcome.WarningTargetScaleMultiplier, Alpha));

	const float CurrentWarningAlpha = FMath::Lerp(
		ActiveExplosionOutcome.WarningStartAlpha,
		ActiveExplosionOutcome.WarningTargetAlpha,
		Alpha
	);

	for (UMaterialInstanceDynamic* DynamicMaterial : WarningDynamicMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetVectorParameterValue(ActiveExplosionOutcome.WarningColorParameterName, ActiveExplosionOutcome.WarningTargetColor);
			DynamicMaterial->SetScalarParameterValue(ActiveExplosionOutcome.WarningAlphaParameterName, CurrentWarningAlpha);
		}
	}

	if (Alpha >= 1.f)
	{
		bWarningEffectActive = false;
	}
}

void AMA_LuckyTreasureChestActor::InitializeWarningDynamicMaterials()
{
	if (!ChestMesh || !WarningDynamicMaterials.IsEmpty())
	{
		return;
	}

	const int32 MaterialCount = ChestMesh->GetNumMaterials();
	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		UMaterialInterface* Material = ChestMesh->GetMaterial(Index);
		if (!Material)
		{
			continue;
		}

		if (UMaterialInstanceDynamic* DynamicMaterial = ChestMesh->CreateDynamicMaterialInstance(Index, Material))
		{
			WarningDynamicMaterials.Add(DynamicMaterial);
		}
	}
}

AMA_TelegraphActor* AMA_LuckyTreasureChestActor::SpawnExplosionTelegraph(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	if (!Outcome.TelegraphActorClass)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	if (IsValid(ActiveTelegraph))
	{
		return ActiveTelegraph;
	}

	const FTransform WorldTransform = Outcome.TelegraphOffsetTransform * GetActorTransform();
	FRotator SpawnRotation = WorldTransform.GetRotation().Rotator();
	SpawnRotation.Pitch -= 90.f;
	SpawnRotation.Roll = 0.f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ActiveTelegraph = World->SpawnActor<AMA_TelegraphActor>(
		Outcome.TelegraphActorClass,
		WorldTransform.GetLocation(),
		SpawnRotation,
		SpawnParams
	);

	if (IsValid(ActiveTelegraph))
	{
		ActiveTelegraph->InitializeTelegraph(Outcome.TelegraphMaterial, Outcome.TelegraphHalfExtent, 0.f);
	}

	return ActiveTelegraph;
}

void AMA_LuckyTreasureChestActor::DestroyExplosionTelegraph()
{
	if (IsValid(ActiveTelegraph))
	{
		ActiveTelegraph->DestroyTelegraph();
		ActiveTelegraph = nullptr;
	}
}

void AMA_LuckyTreasureChestActor::ApplyExplosionDamage(const FMA_LuckyTreasureChestOutcome& Outcome)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || Outcome.ExplosionRadius <= 0.f || Outcome.ExplosionDamage <= 0.f)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	TArray<FOverlapResult> OverlapResults;
	const bool bHit = World->OverlapMultiByObjectType(
		OverlapResults,
		GetActorLocation(),
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(Outcome.ExplosionRadius),
		QueryParams
	);

	if (Outcome.bDrawDebugExplosion)
	{
		DrawDebugSphere(World, GetActorLocation(), Outcome.ExplosionRadius, 16, bHit ? FColor::Red : FColor::Green, false, Outcome.DebugDrawTime, 0, 2.f);
	}

	if (!bHit)
	{
		return;
	}

	TSet<AActor*> UniqueTargets;
	for (const FOverlapResult& Result : OverlapResults)
	{
		if (AActor* ResultActor = Result.GetActor())
		{
			if (IsValid(ResultActor) && ResultActor != this)
			{
				UniqueTargets.Add(ResultActor);
			}
		}
	}

	FRadialDamageEvent RadialDamageEvent;
	RadialDamageEvent.DamageTypeClass = Outcome.ExplosionDamageTypeClass
		? Outcome.ExplosionDamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());
	RadialDamageEvent.Origin = GetActorLocation();
	RadialDamageEvent.Params = FRadialDamageParams(Outcome.ExplosionDamage, 0.f, 0.f, Outcome.ExplosionRadius, 1.f);

	AController* InstigatorController = GetInstigatorController();
	for (AActor* Target : UniqueTargets)
	{
		Target->TakeDamage(Outcome.ExplosionDamage, RadialDamageEvent, InstigatorController, this);
	}
}

void AMA_LuckyTreasureChestActor::HandleSpawnedRewardCollected(AMA_RoomRewardActor* Reward)
{
	if (Reward == SpawnedRewardActor)
	{
		SpawnedRewardActor = nullptr;
		ResolveChest();
	}
}

void AMA_LuckyTreasureChestActor::HandleTrapEnemyDied(AMA_AICharacterBase* DeadAI)
{
	PendingTrapEnemies.RemoveAll([DeadAI](const TWeakObjectPtr<AMA_AICharacterBase>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == DeadAI;
	});

	if (PendingTrapEnemies.IsEmpty())
	{
		ResolveChest();
	}
}

void AMA_LuckyTreasureChestActor::HandleTrapEnemyDestroyed(AActor* DestroyedActor)
{
	HandleTrapEnemyDied(Cast<AMA_AICharacterBase>(DestroyedActor));
}

void AMA_LuckyTreasureChestActor::ResolveChest()
{
	if (bResolved)
	{
		return;
	}

	bResolved = true;
	bInteractionEnabled = false;
	PendingOutcomePlayer = nullptr;
	CleanupPlayerInteraction();
	OnChestResolved();
	NotifyGameModeResolved();
}

void AMA_LuckyTreasureChestActor::NotifyGameModeResolved()
{
	if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->NotifyLuckyTreasureChestResolved(this);
	}
}

void AMA_LuckyTreasureChestActor::CleanupPlayerInteraction()
{
	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}
	else
	{
		InteractDelegateHandle.Reset();
		HideInfoWidget();
	}
}
