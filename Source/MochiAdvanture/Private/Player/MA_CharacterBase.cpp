// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/MA_CharacterBase.h"

#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/Components/MA_CameraEffectComponent.h"
#include "Player/Components/MA_ComboComponent.h"
#include "Player/Components/MA_DodgeComponent.h"
#include "Player/Components/MA_PostProcessComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interface/MA_AimTargetInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_GeneralSettingsSubsystem.h"
#include "UI/MA_PlayerFloatingMessageWidget.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_EffectFunctionLibrary.h"
#include "Utility/MA_FootRingComponent.h"
#include "Player/Effects/MA_GhostMeshActor.h"

namespace
{
	constexpr int32 PlayerOutlineStencilValue = 1;
}

AMA_CharacterBase::AMA_CharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMA_PlayerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	bUseControllerRotationYaw = false;

	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bDoCollisionTest = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 1080.0f, 0.0f);

	CombatComponent = CreateDefaultSubobject<UMA_CombatComponent>(TEXT("CombatComponent"));
	DodgeComponent = CreateDefaultSubobject<UMA_DodgeComponent>(TEXT("DodgeComponent"));
	ActiveSkillComponent = CreateDefaultSubobject<UMA_ActiveSkillComponent>(TEXT("ActiveSkillComponent"));
	ComboComponent = CreateDefaultSubobject<UMA_ComboComponent>(TEXT("ComboComponent"));
	PostProcessComponent = CreateDefaultSubobject<UMA_PostProcessComponent>(TEXT("PostProcessComponent"));
	CameraEffectComponent = CreateDefaultSubobject<UMA_CameraEffectComponent>(TEXT("CameraEffectComponent"));
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("PlayerCharacter"));
	GetMesh()->SetReceivesDecals(false);
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(PlayerOutlineStencilValue);

	AudioListenerComponent = CreateDefaultSubobject<USceneComponent>(TEXT("AudioListenerComponent"));
	AudioListenerComponent->SetupAttachment(RootComponent);
	AudioListenerComponent->SetUsingAbsoluteRotation(true);

	FootRingComponent = CreateDefaultSubobject<UMA_FootRingComponent>(TEXT("FootRingComponent"));
	FootRingComponent->SetupAttachment(RootComponent);
}

void AMA_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	static const FGameplayTag AliveTag = FGameplayTag::RequestGameplayTag(TEXT("State.Life.Alive"));
	AddRuntimeTag(AliveTag);

	BindDelegates();
	InitializeHitFlashMaterials();
	OnRuntimeStatChanged.Broadcast(RuntimeStats);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			bAutoAimEnabled = GeneralSettings->IsAutoAimEnabled();
			GeneralSettings->OnAutoAimEnabledChanged.RemoveAll(this);
			GeneralSettings->OnAutoAimEnabledChanged.AddUObject(this, &AMA_CharacterBase::HandleAutoAimSettingChanged);
		}
	}

	OnEnemyKilled.RemoveDynamic(this, &AMA_CharacterBase::HandleEnemyKilled);
	OnEnemyKilled.AddDynamic(this, &AMA_CharacterBase::HandleEnemyKilled);

	// 쿼터뷰 카메라 방향에 맞춰 AudioListener 회전을 고정
	if (AudioListenerComponent && Camera)
	{
		AudioListenerComponent->SetWorldRotation(Camera->GetComponentRotation());
	}
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetAudioListenerOverride(AudioListenerComponent, FVector::ZeroVector, FRotator::ZeroRotator);
	}

	SetAIOcclusionFadeActive(1.f);
	UpdateAIOcclusionFadeParameters();
}

void AMA_CharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	SetRotationByIntersection(DeltaTime);
	UpdateHitAlpha(DeltaTime);
	UpdateAIOcclusionFadeParameters();
}

void AMA_CharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PlayerMessageTimerHandle);
	PlayerMessageQueue.Empty();
	bProcessingPlayerMessageQueue = false;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMA_GeneralSettingsSubsystem* GeneralSettings = GI->GetSubsystem<UMA_GeneralSettingsSubsystem>())
		{
			GeneralSettings->OnAutoAimEnabledChanged.RemoveAll(this);
		}
	}

	SetAIOcclusionFadeActive(0.f);
	OnEnemyKilled.RemoveDynamic(this, &AMA_CharacterBase::HandleEnemyKilled);

	Super::EndPlay(EndPlayReason);
}

// ─────────────────────────────────────────────────────────────
//  Damage / Death
// ─────────────────────────────────────────────────────────────

float AMA_CharacterBase::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	class AController* EventInstigator, AActor* DamageCauser)
{
	static const FGameplayTag DeadTag              = FGameplayTag::RequestGameplayTag(TEXT("State.Life.Dead"));
	static const FGameplayTag ImmuneDamageTag      = FGameplayTag::RequestGameplayTag(TEXT("State.Immune.Damage"));
	static const FGameplayTag ImmuneDamageDodgeTag = FGameplayTag::RequestGameplayTag(TEXT("State.Immune.Damage.Dodge"));
	if (HasRuntimeTag(DeadTag)) return 0.f;
	if (HasRuntimeTag(ImmuneDamageTag))
	{
		FGameplayTagContainer BlockingTags;
		if (HasRuntimeTag(ImmuneDamageDodgeTag))
		{
			OnDodgeSuccess.Broadcast();
			ShowPlayerMessageImmediate(DodgeSuccessMessage, DodgeSuccessMessageColor);
			PlayRandomSFX(SFXSet.DodgeSuccess);
			const FVector FloorLocation = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
			PlayRandomVFX(DodgeSuccessVFX, FloorLocation, GetActorRotation());
			SpawnDodgeSuccessGhost();
			UMA_EffectFunctionLibrary::PlayHitStop(this, DodgeSuccessHitStopTimeDilation, DodgeSuccessHitStopDuration,
				DodgeSuccessHitStopRecoveryDuration, DodgeSuccessHitStopRecoverySteps);
		}

		for (const FGameplayTag& RuntimeTag : RuntimeTags)
		{
			if (RuntimeTag.MatchesTag(ImmuneDamageTag))
			{
				BlockingTags.AddTag(RuntimeTag);
			}
		}

		if (BlockingTags.IsEmpty())
		{
			BlockingTags.AddTag(ImmuneDamageTag);
		}

		OnDamageBlocked.Broadcast(this, DamageAmount, DamageEvent.DamageTypeClass ? DamageEvent.DamageTypeClass->GetDefaultObject<UDamageType>() : nullptr, BlockingTags, EventInstigator, DamageCauser);
		return 0.f;
	}

	FMAPlayerRuntimeStatSet CachedStats = GetRuntimeStats();
	CachedStats.CurrentHealth = FMath::Max(0.f, CachedStats.CurrentHealth - DamageAmount);
	SetRuntimeStats(CachedStats);
	OnActualDamageTaken.Broadcast(this, DamageAmount, DamageEvent.DamageTypeClass ? DamageEvent.DamageTypeClass->GetDefaultObject<UDamageType>() : nullptr, EventInstigator, DamageCauser);

	ShakeCamera(1.f);
	PlayHitStop(DamageHitStopTimeDilation, DamageHitStopDuration, DamageHitStopRecoveryDuration, DamageHitStopRecoverySteps);
	TriggerHitFlash();
	if (PostProcessComponent)
	{
		PostProcessComponent->TriggerHitStopEffect();
	}

	FVector HitLocation = GetActorLocation();
	FVector ShotFromDirection = FVector::ZeroVector;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamage = static_cast<const FPointDamageEvent&>(DamageEvent);
		HitLocation = PointDamage.HitInfo.ImpactPoint;
		ShotFromDirection = PointDamage.ShotDirection;
	}

	PlayRandomSFX(SFXSet.Hit);
	const FVector Dir = ShotFromDirection.IsNearlyZero() ? GetActorForwardVector() : -ShotFromDirection.GetSafeNormal();
	PlayRandomVFX(VFXSet.Hit, HitLocation, Dir.Rotation());

	if (CachedStats.CurrentHealth > 0.f && HitReactMontage)
	{
		PlayAnimMontage(HitReactMontage);
	}

	if (CachedStats.CurrentHealth <= 0.f)
	{
		Dead();
	}

	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

void AMA_CharacterBase::Dead()
{
	static const FGameplayTag AliveTag = FGameplayTag::RequestGameplayTag(TEXT("State.Life.Alive"));
	static const FGameplayTag DeadTag  = FGameplayTag::RequestGameplayTag(TEXT("State.Life.Dead"));
	RemoveRuntimeTag(AliveTag);
	AddRuntimeTag(DeadTag);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->DisableInput(PC);
	}
	GetCharacterMovement()->DisableMovement();

	if (FootRingComponent)
	{
		FootRingComponent->SetRingVisible(false);
	}

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetSimulatePhysics(true);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SetCanBeDamaged(false);
	if (CombatComponent)
	{
		CombatComponent->DeactivateAllPassiveEffects();
	}
	SetAIOcclusionFadeActive(0.f);
	SetActorTickEnabled(false);

	PlayRandomSFX(SFXSet.Death);
	PlayRandomVFX(VFXSet.Death, GetActorLocation(), GetActorRotation());

	OnDead.Broadcast();
}

void AMA_CharacterBase::Heal(float Amount)
{
	if (Amount <= 0.f) return;

	FMAPlayerRuntimeStatSet NewStats = RuntimeStats;
	NewStats.CurrentHealth = FMath::Clamp(NewStats.CurrentHealth + Amount, 0.f, NewStats.MaxHealth);
	SetRuntimeStats(NewStats);
}

void AMA_CharacterBase::ShowPlayerMessage(const FText& Message, FLinearColor Color)
{
	if (Message.IsEmpty())
	{
		return;
	}

	FMAPlayerFloatingMessageEntry MessageEntry;
	MessageEntry.Message = Message;
	MessageEntry.Color = Color;
	PlayerMessageQueue.Add(MessageEntry);

	if (!bProcessingPlayerMessageQueue)
	{
		bProcessingPlayerMessageQueue = true;
		ProcessNextPlayerMessage();
	}
}

void AMA_CharacterBase::ShowPlayerMessageImmediate(const FText& Message, FLinearColor Color)
{
	if (Message.IsEmpty())
	{
		return;
	}

	FMAPlayerFloatingMessageEntry MessageEntry;
	MessageEntry.Message = Message;
	MessageEntry.Color = Color;
	SpawnPlayerMessageWidget(MessageEntry);
}

void AMA_CharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	AMA_PlayerStateBase* PS = GetMAPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Error, TEXT("[CharacterBase] OnRep_PlayerState: PlayerState is NULL on %s"), *GetName());
		return;
	}

	FMAPlayerRuntimeStatSet Stats(GetRuntimeStats());
	Stats.MaxHealth = PS->GetFinalStats().MaxHealth;
	SetRuntimeStats(Stats);
}

// ─────────────────────────────────────────────────────────────
//  Combat / Input
// ─────────────────────────────────────────────────────────────

void AMA_CharacterBase::Attack() const
{
	if (CombatComponent)
	{
		if (CombatComponent->GetCurrentAttackStyle().bIsChargeAttack)
		{
			CombatComponent->TryStartCharge();
		}
		else
		{
			CombatComponent->TryStartAttack();
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[CharacterBase] Attack: CombatComponent is NULL on %s"), *GetName());
	}
}

void AMA_CharacterBase::AttackReleased() const
{
	if (CombatComponent)
	{
		CombatComponent->TryReleaseCharge();
	}
}

void AMA_CharacterBase::Dodge(FVector DodgeWorldDir)
{
	DodgeWorldDir.Z = 0.f;
	FMADodgeInputContext InputContext;
	InputContext.MoveWorldDir = DodgeWorldDir.GetSafeNormal2D();
	InputContext.bHasMoveWorldDir = !InputContext.MoveWorldDir.IsNearlyZero();
	InputContext.AimWorldLocation = GetIntersection();
	InputContext.bHasAimWorldLocation = !InputContext.AimWorldLocation.IsNearlyZero();
	Dodge(InputContext);
}

void AMA_CharacterBase::Dodge(const FMADodgeInputContext& InputContext)
{
	if (DodgeComponent)
	{
		DodgeComponent->TryStartDodge(InputContext);
	}
}

bool AMA_CharacterBase::ActivateActiveSkill(int32 SlotIndex, const FMAActiveSkillInputContext& InputContext)
{
	return ActiveSkillComponent && ActiveSkillComponent->TryActivateSkill(SlotIndex, InputContext);
}

void AMA_CharacterBase::ShakeCamera(float ShakeScale)
{
	if (CameraEffectComponent)
	{
		CameraEffectComponent->ShakeCamera(CameraShakeClass, ShakeScale);
		return;
	}

	UMA_EffectFunctionLibrary::ShakeCamera(this, CameraShakeClass, ShakeScale);
}

void AMA_CharacterBase::PlayHitStop(const float TimeDilation, const float Duration, const float RecoveryDuration, const int32 RecoverySteps)
{
	UMA_EffectFunctionLibrary::PlayHitStop(this, TimeDilation, Duration, RecoveryDuration, RecoverySteps);
}

// ─────────────────────────────────────────────────────────────
//  Getter
// ─────────────────────────────────────────────────────────────

UMA_CombatComponent* AMA_CharacterBase::GetMACombatComponent() const
{
	return CombatComponent;
}

UMA_PlayerMovementComponent* AMA_CharacterBase::GetMAMovementComponent() const
{
	return Cast<UMA_PlayerMovementComponent>(GetCharacterMovement());
}

AMA_PlayerStateBase* AMA_CharacterBase::GetMAPlayerState() const
{
	return GetPlayerState<AMA_PlayerStateBase>();
}

// ─────────────────────────────────────────────────────────────
//  Runtime Tag
// ─────────────────────────────────────────────────────────────

void AMA_CharacterBase::AddRuntimeTag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;

	int32& TagCount = RuntimeTagCounts.FindOrAdd(InTag);
	++TagCount;
	if (TagCount == 1)
	{
		RuntimeTags.AddTag(InTag);
		OnRuntimeTagChanged.Broadcast(InTag);
	}
}

void AMA_CharacterBase::AddRuntimeTags(FGameplayTagContainer& InTags)
{
	for (const auto InTag : InTags)
	{
		AddRuntimeTag(InTag);
	}
}

void AMA_CharacterBase::RemoveRuntimeTag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;

	int32* TagCount = RuntimeTagCounts.Find(InTag);
	if (!TagCount)
	{
		if (RuntimeTags.HasTagExact(InTag))
		{
			RuntimeTags.RemoveTag(InTag);
			OnRuntimeTagChanged.Broadcast(InTag);
		}
		return;
	}

	--(*TagCount);
	if (*TagCount <= 0)
	{
		RuntimeTagCounts.Remove(InTag);
		RuntimeTags.RemoveTag(InTag);
		OnRuntimeTagChanged.Broadcast(InTag);
	}
}

void AMA_CharacterBase::RemoveRuntimeTags(FGameplayTagContainer& InTags)
{
	for (const auto InTag : InTags)
	{
		RemoveRuntimeTag(InTag);
	}
}

bool AMA_CharacterBase::HasRuntimeTag(FGameplayTag InTag) const
{
	return RuntimeTags.HasTag(InTag);
}

bool AMA_CharacterBase::HasEffectiveTag(FGameplayTag InTag) const
{
	if (RuntimeTags.HasTag(InTag)) return true;
	const AMA_PlayerStateBase* PS = GetMAPlayerState();
	return PS && PS->HasPersistentTag(InTag);
}

bool AMA_CharacterBase::HasAllRuntimeTags(const FGameplayTagContainer& InTags) const
{
	return RuntimeTags.HasAll(InTags);
}

bool AMA_CharacterBase::HasAnyRuntimeTags(const FGameplayTagContainer& InTags) const
{
	return RuntimeTags.HasAny(InTags);
}

const FGameplayTagContainer& AMA_CharacterBase::GetRuntimeTags() const
{
	return RuntimeTags;
}

// ─────────────────────────────────────────────────────────────
//  Private — Binding / Handlers
// ─────────────────────────────────────────────────────────────

void AMA_CharacterBase::BindDelegates()
{
	AMA_PlayerStateBase* PS = GetPlayerState<AMA_PlayerStateBase>();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CharacterBase] BindDelegates: PlayerState is NULL on %s — delegates not bound. This is expected on clients before replication."), *GetName());
		return;
	}

	PS->OnFinalStatsChanged.RemoveAll(this);
	PS->OnFinalStatsChanged.AddUObject(this, &AMA_CharacterBase::HandleFinalStatsChanged);
	HandleFinalStatsChanged(PS->GetFinalStats());

	OnRuntimeTagChanged.RemoveAll(this);
	OnRuntimeTagChanged.AddDynamic(this, &AMA_CharacterBase::HandleRuntimeTagChanged);
	for (const auto InTag : RuntimeTags)
	{
		HandleRuntimeTagChanged(InTag);
	}

	OnRuntimeStatChanged.RemoveAll(this);
	OnRuntimeStatChanged.AddDynamic(this, &AMA_CharacterBase::HandleRuntimeStatsChanged);
	HandleRuntimeStatsChanged(RuntimeStats);

}

void AMA_CharacterBase::HandleFinalStatsChanged(const FMAPlayerStatSet& InFinalStats)
{
	GetCharacterMovement()->MaxAcceleration = InFinalStats.MaxSpeed * 3.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 0.f;
	GetCharacterMovement()->bUseSeparateBrakingFriction = true;
	GetCharacterMovement()->BrakingFriction = InFinalStats.MaxSpeed * 0.015f;
	RefreshMovementByRuntimeTags();

	// MaxHealth가 변경되면 RuntimeStats에 반영하고, CurrentHealth는 새 MaxHealth 범위로만 클램핑한다.
	const float NewMaxHealth = InFinalStats.MaxHealth;
	if (!FMath::IsNearlyEqual(RuntimeStats.MaxHealth, NewMaxHealth))
	{
		FMAPlayerRuntimeStatSet NewStats = RuntimeStats;
		NewStats.MaxHealth = NewMaxHealth;
		NewStats.CurrentHealth = FMath::Clamp(NewStats.CurrentHealth, 0.f, NewMaxHealth);
		SetRuntimeStats(NewStats);
	}
}

void AMA_CharacterBase::HandleRuntimeTagChanged(const FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;

	static const FGameplayTag SlowTag      = FGameplayTag::RequestGameplayTag(TEXT("State.CC.Slow"));
	static const FGameplayTag RootTag      = FGameplayTag::RequestGameplayTag(TEXT("State.CC.Root"));
	static const FGameplayTag CantRotateTag  = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantRotate"));
	//static const FGameplayTag SlowRotateTag  = FGameplayTag::RequestGameplayTag(TEXT("State.CC.SlowRotate"));

	if (InTag.MatchesTag(SlowTag) || InTag.MatchesTag(RootTag))
	{
		RefreshMovementByRuntimeTags();
	}

	if (InTag.MatchesTag(CantRotateTag) /*|| InTag.MatchesTag(SlowRotateTag)*/)
	{
		RefreshRotateByRuntimeTags();
	}
}

void AMA_CharacterBase::HandleRuntimeStatsChanged(const FMAPlayerRuntimeStatSet& InRuntimeStats)
{
	if (PostProcessComponent && InRuntimeStats.MaxHealth > 0.f)
	{
		const float HealthPercent = InRuntimeStats.CurrentHealth / InRuntimeStats.MaxHealth;
		PostProcessComponent->UpdateLowHealthEffect(HealthPercent);
	}
}

// ─────────────────────────────────────────────────────────────
//  Private — Movement / Rotation
// ─────────────────────────────────────────────────────────────

void AMA_CharacterBase::RefreshMovementByRuntimeTags()
{
	AMA_PlayerStateBase* PS = GetMAPlayerState();
	if (!PS) return;

	const float BaseSpeed = PS->GetFinalStats().MaxSpeed;

	static const FGameplayTag RootTag       = FGameplayTag::RequestGameplayTag(TEXT("State.CC.Root"));
	static const FGameplayTag SlowTag       = FGameplayTag::RequestGameplayTag(TEXT("State.CC.Slow"));
	static const FGameplayTag ImmuneSlowTag = FGameplayTag::RequestGameplayTag(TEXT("State.Immune.Slow"));

	float NewSpeed = BaseSpeed;

	if (HasRuntimeTag(RootTag))
	{
		NewSpeed = 0.f;
	}
	else if (HasRuntimeTag(SlowTag) && !PS->HasPersistentTag(ImmuneSlowTag))
	{
		NewSpeed = BaseSpeed * 0.5f;
	}

	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}

void AMA_CharacterBase::RefreshRotateByRuntimeTags()
{
	static const FGameplayTag CantRotateTag       = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantRotate"));
	//static const FGameplayTag SlowRotateTag       = FGameplayTag::RequestGameplayTag(TEXT("State.CC.SlowRotate"));
	//static const FGameplayTag ImmuneSlowRotateTag = FGameplayTag::RequestGameplayTag(TEXT("State.Immune.SlowRotate"));

	FRotator NewRotator(0.f, 1080.f, 0.f);

	//AMA_PlayerStateBase* PS = GetMAPlayerState();
	//const bool bImmuneSlowRotate = PS && PS->HasPersistentTag(ImmuneSlowRotateTag);

	//if (HasEffectiveTag(SlowRotateTag) && !bImmuneSlowRotate)
	//{
	//	NewRotator = FRotator(0.f, 180.f, 0.f);
	//}
	//else
	if (HasEffectiveTag(CantRotateTag))
	{
		NewRotator = FRotator(0.f, 0.f, 0.f);
	}

	GetCharacterMovement()->RotationRate = NewRotator;
}

void AMA_CharacterBase::SetRotationByIntersection(float DeltaTime)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	float MouseX, MouseY;
	if (!PC->GetMousePosition(MouseX, MouseY)) return;

	FVector WorldLocation, WorldDirection;
	if (!PC->DeprojectScreenPositionToWorld(MouseX, MouseY, WorldLocation, WorldDirection)) return;

	const FVector ActorLocation = GetActorLocation();
	const FPlane Plane(ActorLocation, FVector::UpVector);

	SetIntersection(FMath::LinePlaneIntersection(WorldLocation, WorldLocation + WorldDirection * 10000.f, Plane));

	FVector AimPoint = GetResolvedAttackAimPoint();
	FVector Dir = AimPoint - ActorLocation;
	Dir.Z = 0.f;

	if (Dir.IsNearlyZero()) return;

	const FRotator DesiredRot(0.f, Dir.Rotation().Yaw, 0.f);

	if (AController* PSController = GetController())
	{
		PSController->SetControlRotation(DesiredRot);
	}
}

void AMA_CharacterBase::SnapCameraLag()
{
	if (!SpringArm)
	{
		return;
	}

	const FVector ArmOrigin = SpringArm->GetComponentLocation() + SpringArm->TargetOffset;
	SpringArm->PreviousArmOrigin = ArmOrigin;
	SpringArm->PreviousDesiredLoc = ArmOrigin;
	SpringArm->PreviousDesiredRot = SpringArm->GetTargetRotation();
}

// ─────────────────────────────────────────────────────────────
//  Private — Helpers
// ─────────────────────────────────────────────────────────────

void AMA_CharacterBase::HandleAutoAimSettingChanged(bool bEnabled)
{
	bAutoAimEnabled = bEnabled;
}

void AMA_CharacterBase::HandleEnemyKilled()
{
	if (CameraEffectComponent)
	{
		CameraEffectComponent->PlayKillCameraZoom();
	}
}

void AMA_CharacterBase::SpawnDodgeGhost(float EffectiveDuration)
{
	if (!GhostActorClass || GhostInterval <= 0.f) return;

	GetWorldTimerManager().ClearTimer(GhostSpawnTimerHandle);

	const int32 ComputedCount = FMath::Max(1, FMath::FloorToInt(EffectiveDuration * 0.9f / GhostInterval));
	GhostSpawnRemaining = ComputedCount;
	SpawnSingleGhost();

	if (GhostSpawnRemaining > 0)
	{
		GetWorldTimerManager().SetTimer(
			GhostSpawnTimerHandle, this, &AMA_CharacterBase::SpawnSingleGhost,
			GhostInterval, true
		);
	}
}

void AMA_CharacterBase::SpawnDodgeSuccessGhost()
{
	if (!GhostActorClass) return;

	USkeletalMeshComponent* SourceMesh = GetMesh();
	if (!SourceMesh) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_GhostMeshActor* Ghost = GetWorld()->SpawnActor<AMA_GhostMeshActor>(
		GhostActorClass, SourceMesh->GetComponentTransform(), Params
	);

	if (Ghost)
	{
		Ghost->InitSuccessGhost(SourceMesh);
	}
}

void AMA_CharacterBase::SpawnSingleGhost()
{
	USkeletalMeshComponent* SourceMesh = GetMesh();
	if (!SourceMesh) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_GhostMeshActor* Ghost = GetWorld()->SpawnActor<AMA_GhostMeshActor>(
		GhostActorClass, SourceMesh->GetComponentTransform(), Params
	);

	if (Ghost)
	{
		Ghost->InitGhost(SourceMesh);
	}

	if (--GhostSpawnRemaining <= 0)
	{
		GetWorldTimerManager().ClearTimer(GhostSpawnTimerHandle);
	}
}

void AMA_CharacterBase::SetRuntimeStats(FMAPlayerRuntimeStatSet InStats)
{
	RuntimeStats = InStats;
	OnRuntimeStatChanged.Broadcast(RuntimeStats);
}

void AMA_CharacterBase::PlayAttackSFX() const
{
	PlayRandomSFX(SFXSet.Attack);
}

void AMA_CharacterBase::PlayDodgeSFX() const
{
	PlayRandomSFX(SFXSet.Dodge);
}

void AMA_CharacterBase::OverrideSFXSet(const FMACharacterSFXSet& InSFXSet)
{
	auto OverrideIfValid = [](TArray<USoundBase*>& Target, const TArray<USoundBase*>& Source)
	{
		TArray<USoundBase*> ValidSounds;
		for (USoundBase* Sound : Source)
		{
			if (Sound)
			{
				ValidSounds.Add(Sound);
			}
		}

		if (!ValidSounds.IsEmpty())
		{
			Target = MoveTemp(ValidSounds);
		}
	};

	OverrideIfValid(SFXSet.Hit, InSFXSet.Hit);
	OverrideIfValid(SFXSet.Attack, InSFXSet.Attack);
	OverrideIfValid(SFXSet.Death, InSFXSet.Death);
	OverrideIfValid(SFXSet.Dodge, InSFXSet.Dodge);
	OverrideIfValid(SFXSet.DodgeSuccess, InSFXSet.DodgeSuccess);
}

void AMA_CharacterBase::SetSFXSet(const FMACharacterSFXSet& InSFXSet)
{
	SFXSet = InSFXSet;
}

void AMA_CharacterBase::ApplyMesh(USkeletalMesh* NewMesh, TSubclassOf<UAnimInstance> NewAnimClass)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !NewMesh)
	{
		return;
	}

	DynamicMaterials.Empty();
	CurrentHitFlashAlpha = 0.f;
	HitFlashElapsed = 0.f;
	MeshComp->EmptyOverrideMaterials();
	MeshComp->SetSkeletalMesh(NewMesh);
	MeshComp->EmptyOverrideMaterials();

	if (NewAnimClass)
	{
		MeshComp->SetAnimInstanceClass(NewAnimClass);
	}

	InitializeHitFlashMaterials();
}

void AMA_CharacterBase::InitializeHitFlashMaterials()
{
	DynamicMaterials.Empty();

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	const int32 MaterialCount = MeshComp->GetNumMaterials();
	USkeletalMesh* SkeletalMesh = MeshComp->GetSkeletalMeshAsset();
	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		UMaterialInterface* Material = nullptr;
		if (SkeletalMesh && SkeletalMesh->GetMaterials().IsValidIndex(Index))
		{
			Material = SkeletalMesh->GetMaterials()[Index].MaterialInterface;
		}
		if (!Material)
		{
			Material = MeshComp->GetMaterial(Index);
		}
		if (!Material) continue;

		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(Index, Material);
		if (!MID) continue;

		MID->SetVectorParameterValue(TEXT("HitFlashColor"), HitFlashEndColor);
		MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), 0.f);
		DynamicMaterials.Add(MID);
	}
}

void AMA_CharacterBase::TriggerHitFlash()
{
	CurrentHitFlashAlpha = HitFlashMaxAlpha;
	HitFlashElapsed = 0.f;

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (!MID) continue;
		MID->SetVectorParameterValue(TEXT("HitFlashColor"), HitFlashStartColor);
		MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), CurrentHitFlashAlpha);
	}
}

void AMA_CharacterBase::UpdateHitAlpha(float DeltaTime)
{
	if (CurrentHitFlashAlpha <= 0.f) return;

	HitFlashElapsed += DeltaTime;

	const float WhiteDuration = FMath::Max(HitFlashWhiteDuration, 0.f);
	const float FadeDuration = FMath::Max(HitFlashFadeDuration, 0.01f);
	const float FadeElapsed = FMath::Max(0.f, HitFlashElapsed - WhiteDuration);
	const float FadeAlpha = FMath::Clamp(FadeElapsed / FadeDuration, 0.f, 1.f);
	const FLinearColor CurrentColor = FLinearColor::LerpUsingHSV(HitFlashStartColor, HitFlashEndColor, FadeAlpha);

	CurrentHitFlashAlpha = HitFlashMaxAlpha * (1.f - FadeAlpha);

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("HitFlashColor"), CurrentColor);
			MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), CurrentHitFlashAlpha);
		}
	}
}

void AMA_CharacterBase::UpdateAIOcclusionFadeParameters() const
{
	UWorld* World = GetWorld();
	if (!World || !AIOcclusionFadeParameterCollection)
	{
		return;
	}

	UMaterialParameterCollectionInstance* CollectionInstance = World->GetParameterCollectionInstance(AIOcclusionFadeParameterCollection);
	if (!CollectionInstance)
	{
		return;
	}

	const auto SetLocationParameter = [this, CollectionInstance](FName ParameterName, const FVector& Location, const TCHAR* DebugLabel)
	{
		if (ParameterName.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("[AIOcclusionFade] %s parameter name is None on %s."), DebugLabel, *GetName());
			return false;
		}

		const bool bSet = CollectionInstance->SetVectorParameterValue(
			ParameterName,
			FLinearColor(Location.X, Location.Y, Location.Z, 1.f)
		);

		if (!bSet)
		{
			UE_LOG(LogTemp, Warning, TEXT("[AIOcclusionFade] Failed to set %s parameter '%s' on MPC '%s' for %s."),
				DebugLabel,
				*ParameterName.ToString(),
				*AIOcclusionFadeParameterCollection->GetName(),
				*GetName());
		}

		return bSet;
	};

	const FVector PlayerLocation = GetActorLocation();
	SetLocationParameter(AIOcclusionFadePlayerLocationParameterName, PlayerLocation, TEXT("PlayerLocation"));

	FVector CameraComponentLocation = PlayerLocation;
	if (Camera)
	{
		CameraComponentLocation = Camera->GetComponentLocation();
	}

	FVector CameraLocation = CameraComponentLocation;
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			CameraLocation = PC->PlayerCameraManager->GetCameraLocation();
		}
	}

	SetLocationParameter(AIOcclusionFadeCameraLocationParameterName, CameraLocation, TEXT("CameraLocation"));
}

void AMA_CharacterBase::SetAIOcclusionFadeActive(float ActiveValue) const
{
	UWorld* World = GetWorld();
	if (!World || !AIOcclusionFadeParameterCollection || AIOcclusionFadeActiveParameterName.IsNone())
	{
		return;
	}

	UMaterialParameterCollectionInstance* CollectionInstance = World->GetParameterCollectionInstance(AIOcclusionFadeParameterCollection);
	if (!CollectionInstance)
	{
		return;
	}

	const bool bSet = CollectionInstance->SetScalarParameterValue(AIOcclusionFadeActiveParameterName, ActiveValue);
	if (!bSet)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AIOcclusionFade] Failed to set Active parameter '%s' on MPC '%s' for %s."),
			*AIOcclusionFadeActiveParameterName.ToString(),
			*AIOcclusionFadeParameterCollection->GetName(),
			*GetName());
	}
}

void AMA_CharacterBase::PlayRandomSFX(const TArray<USoundBase*>& SFXArray) const
{
	if (SFXArray.IsEmpty()) return;

	USoundBase* Sound = SFXArray[FMath::RandRange(0, SFXArray.Num() - 1)];
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

void AMA_CharacterBase::PlayRandomVFX(const TArray<TObjectPtr<UNiagaraSystem>>& VFXArray, const FVector& Location, const FRotator& Rotation) const
{
	if (VFXArray.IsEmpty()) return;

	UNiagaraSystem* System = VFXArray[FMath::RandRange(0, VFXArray.Num() - 1)];
	if (System)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			System,
			Location,
			Rotation,
			GetActorScale3D() * VFXSet.Scale,
			true,
			true,
			ENCPoolMethod::AutoRelease
		);
	}
}

void AMA_CharacterBase::ProcessNextPlayerMessage()
{
	if (PlayerMessageQueue.IsEmpty())
	{
		bProcessingPlayerMessageQueue = false;
		return;
	}

	bProcessingPlayerMessageQueue = true;

	const FMAPlayerFloatingMessageEntry MessageEntry = PlayerMessageQueue[0];
	PlayerMessageQueue.RemoveAt(0);
	SpawnPlayerMessageWidget(MessageEntry);

	GetWorldTimerManager().SetTimer(
		PlayerMessageTimerHandle,
		this,
		&AMA_CharacterBase::ProcessNextPlayerMessage,
		FMath::Max(PlayerMessageInterval, 0.01f),
		false
	);
}

void AMA_CharacterBase::SpawnPlayerMessageWidget(const FMAPlayerFloatingMessageEntry& MessageEntry)
{
	if (!PlayerMessageWidgetClass)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC)
	{
		return;
	}

	UMA_PlayerFloatingMessageWidget* Widget = CreateWidget<UMA_PlayerFloatingMessageWidget>(PC, PlayerMessageWidgetClass);
	if (!Widget)
	{
		return;
	}

	const float CapsuleHalfHeight = GetCapsuleComponent()
		? GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 0.f;
	const FVector SpawnWorldPos = GetActorLocation() + FVector(0.f, 0.f, CapsuleHalfHeight + PlayerMessageZOffset);

	Widget->SetMessage(MessageEntry.Message);
	Widget->SetMessageColor(MessageEntry.Color);
	Widget->SetSpawnWorldPos(SpawnWorldPos);
	Widget->AddToViewport();
	Widget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
}

void AMA_CharacterBase::SetIntersection(const FVector& Value)
{
	Intersection = Value;
}

FVector AMA_CharacterBase::GetResolvedAttackAimPoint() const
{
	const FVector ActorLocation = GetActorLocation();
	FVector AimPoint = GetIntersection();

	if (bAutoAimEnabled && CombatComponent && CombatComponent->GetCurrentAttackStyle().bUseAimAssist)
	{
		if (AActor* BestTarget = FindBestAimTarget())
		{
			AimPoint = BestTarget->GetActorLocation();
			AimPoint.Z = ActorLocation.Z;
		}
	}

	return AimPoint;
}

AActor* AMA_CharacterBase::FindBestAimTarget() const
{
	const FVector PlayerLocation = GetActorLocation();
	const FVector AimDir = (GetIntersection() - PlayerLocation).GetSafeNormal2D();

	if (AimDir.IsNearlyZero()) return nullptr;

	TArray<FOverlapResult> OverlapResults;

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->OverlapMultiByObjectType(
		OverlapResults, PlayerLocation, FQuat::Identity,
		ObjectQueryParams, FCollisionShape::MakeSphere(AimAssistRange), QueryParams
	);

	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(AimAssistConeHalfAngleDeg));

	AActor* BestActor = nullptr;
	float BestDot = -1.f;

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* Target = Result.GetActor();
		if (!IsValid(Target)) continue;
		if (!Target->GetClass()->ImplementsInterface(UMA_AimTargetInterface::StaticClass())) continue;

		const FVector ToEnemy = (Target->GetActorLocation() - PlayerLocation).GetSafeNormal2D();
		const float Dot = FVector::DotProduct(AimDir, ToEnemy);

		if (Dot < CosHalfAngle) continue;

		if (Dot > BestDot)
		{
			BestDot = Dot;
			BestActor = Target;
		}
	}

	return BestActor;
}
