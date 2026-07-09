#include "Player/ActiveSkill/MA_ActiveSkill_DashSlash.h"

#include "AI/MA_AICharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "Player/MA_CharacterBase.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Effects/MA_GhostMeshActor.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_DamageTargetPolicy.h"

bool UMA_ActiveSkill_DashSlash::CanActivate(
	const AMA_CharacterBase* Character,
	const UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex,
	const FMAActiveSkillInputContext& InputContext) const
{
	if (!Super::CanActivate(Character, ActiveSkillComponent, SlotIndex, InputContext) || DashDistance <= 0.f)
	{
		return false;
	}

	FVector DashDirection = FVector::ZeroVector;
	return ResolveDashDirection(Character, InputContext, DashDirection);
}

bool UMA_ActiveSkill_DashSlash::Activate(
	AMA_CharacterBase* Character,
	UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex,
	const FMAActiveSkillInputContext& InputContext)
{
	if (!CanActivate(Character, ActiveSkillComponent, SlotIndex, InputContext))
	{
		return false;
	}

	FVector DashDirection = FVector::ZeroVector;
	if (!ResolveDashDirection(Character, InputContext, DashDirection))
	{
		return false;
	}

	const FVector StartLocation = Character->GetActorLocation();
	FVector TargetLocation = StartLocation;
	if (!ResolveTargetLocation(Character, DashDirection, TargetLocation))
	{
		return false;
	}

	if (FVector::DistSquared2D(StartLocation, TargetLocation) < FMath::Square(MinTravelDistance))
	{
		return false;
	}

	const FRotator DashRotation = DashDirection.Rotation();
	if (!PlayDashSlashMontage(Character))
	{
		return false;
	}
	FaceDashDirection(Character, DashDirection);

	SpawnVFX(Character, StartVFX, StartLocation, DashRotation, StartLocation, TargetLocation);
	SpawnStartGhost(Character);

	PlayActiveSkillSFX(Character);

	const int32 SkillLevel = ActiveSkillComponent ? ActiveSkillComponent->GetSkillLevelInSlot(SlotIndex) : 1;
	const float DamageMultiplier = GetLevelPowerMultiplier(SkillLevel);
	UNiagaraComponent* AttachedTrailVFX = bAttachTrailVFXToMesh
		? SpawnAttachedTrailVFX(Character, DashRotation, StartLocation, TargetLocation)
		: nullptr;

	MoveCharacterAlongDash(Character, StartLocation, TargetLocation, DashDirection, AttachedTrailVFX,
		ActiveSkillComponent, SlotIndex, DamageMultiplier);

	return true;
}

bool UMA_ActiveSkill_DashSlash::ResolveDashDirection(const AMA_CharacterBase* Character,
	const FMAActiveSkillInputContext& InputContext, FVector& OutDashDirection) const
{
	if (!Character)
	{
		return false;
	}

	FVector DashDirection = FVector::ZeroVector;
	if (bUseMoveInputDirection && InputContext.bHasMoveWorldDir && !InputContext.MoveWorldDir.IsNearlyZero())
	{
		DashDirection = InputContext.MoveWorldDir;
	}
	else
	{
		const FVector AimLocation = InputContext.bHasAimWorldLocation
			? InputContext.AimWorldLocation
			: Character->GetIntersection();
		DashDirection = AimLocation - Character->GetActorLocation();
	}

	DashDirection.Z = 0.f;
	DashDirection = DashDirection.GetSafeNormal();
	if (DashDirection.IsNearlyZero())
	{
		DashDirection = Character->GetActorForwardVector();
		DashDirection.Z = 0.f;
		DashDirection = DashDirection.GetSafeNormal();
		if (DashDirection.IsNearlyZero())
		{
			return false;
		}
	}

	OutDashDirection = DashDirection;
	return true;
}

bool UMA_ActiveSkill_DashSlash::ResolveTargetLocation(AMA_CharacterBase* Character, const FVector& DashDirection,
	FVector& OutTargetLocation) const
{
	if (!Character || DashDistance <= 0.f)
	{
		return false;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector StartLocation = Character->GetActorLocation();
	const FVector DesiredLocation = StartLocation + DashDirection * DashDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ActiveSkillDashSlashMovement), false, Character);
	QueryParams.AddIgnoredActor(Character);

	FCollisionResponseParams ResponseParams = FCollisionResponseParams::DefaultResponseParam;
	ResponseParams.CollisionResponse.SetResponse(MACollisionChannels::EnemyCharacter, ECR_Ignore);

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		StartLocation,
		DesiredLocation,
		MACollisionChannels::PlayerCharacter,
		QueryParams,
		ResponseParams
	);

	FVector CandidateLocation = DesiredLocation;
	if (bHit && Hit.bBlockingHit)
	{
		const float AllowedDistance = FMath::Max(0.f, Hit.Distance - WallStopOffset);
		CandidateLocation = StartLocation + DashDirection * AllowedDistance;
	}

	OutTargetLocation = CandidateLocation;
	return true;
}

bool UMA_ActiveSkill_DashSlash::PlayDashSlashMontage(AMA_CharacterBase* Character) const
{
	if (DashSlashMontages.IsEmpty())
	{
		return true;
	}

	UAnimMontage* Montage = SelectDashSlashMontage();
	if (!Montage)
	{
		return false;
	}

	UAnimInstance* AnimInstance = Character && Character->GetMesh()
		? Character->GetMesh()->GetAnimInstance()
		: nullptr;
	if (!AnimInstance)
	{
		return false;
	}

	return AnimInstance->Montage_Play(Montage, ResolveMontagePlayRate(Character)) > 0.f;
}

UAnimMontage* UMA_ActiveSkill_DashSlash::SelectDashSlashMontage() const
{
	TArray<UAnimMontage*> ValidMontages;
	for (UAnimMontage* Montage : DashSlashMontages)
	{
		if (Montage)
		{
			ValidMontages.Add(Montage);
		}
	}

	if (ValidMontages.IsEmpty())
	{
		return nullptr;
	}

	return ValidMontages[FMath::RandHelper(ValidMontages.Num())];
}

float UMA_ActiveSkill_DashSlash::ResolveMontagePlayRate(const AMA_CharacterBase* Character) const
{
	const AMA_PlayerStateBase* PlayerState = Character ? Character->GetMAPlayerState() : nullptr;
	const float AttackSpeed = PlayerState ? PlayerState->GetFinalStats().AttackSpeed : 1.f;
	return FMath::Max(AttackSpeed * MontagePlayRateMultiplier, KINDA_SMALL_NUMBER);
}

void UMA_ActiveSkill_DashSlash::FaceDashDirection(AMA_CharacterBase* Character, const FVector& DashDirection) const
{
	if (!Character || DashDirection.IsNearlyZero())
	{
		return;
	}

	const FRotator DesiredRotation(0.f, DashDirection.Rotation().Yaw, 0.f);
	if (AController* Controller = Character->GetController())
	{
		Controller->SetControlRotation(DesiredRotation);
	}
	Character->SetActorRotation(DesiredRotation);
}

void UMA_ActiveSkill_DashSlash::SpawnStartGhost(AMA_CharacterBase* Character) const
{
	if (!bSpawnStartGhost || !Character || !Character->GetGhostActorClass())
	{
		return;
	}

	USkeletalMeshComponent* SourceMesh = Character->GetMesh();
	UWorld* World = Character->GetWorld();
	if (!SourceMesh || !World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_GhostMeshActor* Ghost = World->SpawnActor<AMA_GhostMeshActor>(
		Character->GetGhostActorClass(),
		SourceMesh->GetComponentTransform(),
		Params
	);

	if (!Ghost)
	{
		return;
	}

	Ghost->InitTimedGhost(
		SourceMesh,
		StartGhostMaterial,
		StartGhostOpacity,
		StartGhostFadeInDuration,
		StartGhostHoldDuration,
		StartGhostFadeOutDuration,
		StartGhostMeshScale
	);
}

void UMA_ActiveSkill_DashSlash::MoveCharacterAlongDash(AMA_CharacterBase* Character, const FVector& StartLocation,
	const FVector& TargetLocation, const FVector& DashDirection, UNiagaraComponent* AttachedTrailVFX,
	UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex, float DamageMultiplier) const
{
	if (!Character)
	{
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return;
	}

	const FRotator DashRotation = DashDirection.Rotation();
	const float TravelDuration = FMath::Max(0.f, DashTravelDuration);
	if (TravelDuration <= KINDA_SMALL_NUMBER)
	{
		FaceDashDirection(Character, DashDirection);
		FHitResult MoveHit;
		Character->SetActorLocation(TargetLocation, false, &MoveHit, ETeleportType::TeleportPhysics);
		const FVector EndLocation = Character->GetActorLocation();

		if (!AttachedTrailVFX)
		{
			const FVector TrailLocation = (StartLocation + EndLocation) * 0.5f;
			SpawnVFX(Character, TrailVFX, TrailLocation, DashRotation, StartLocation, EndLocation);
		}
		SpawnVFX(Character, EndVFX, EndLocation, DashRotation, StartLocation, EndLocation);
		ApplyPathDamage(Character, StartLocation, EndLocation, DashDirection, ActiveSkillComponent, SlotIndex,
			DamageMultiplier);
		DeactivateAttachedTrailVFX(Character, AttachedTrailVFX);
		return;
	}

	TWeakObjectPtr<AMA_CharacterBase> WeakCharacter(Character);
	TWeakObjectPtr<UMA_ActiveSkill_DashSlash> WeakSkill(const_cast<UMA_ActiveSkill_DashSlash*>(this));
	TWeakObjectPtr<UMA_ActiveSkillComponent> WeakActiveSkillComponent(ActiveSkillComponent);
	TWeakObjectPtr<UNiagaraComponent> WeakTrailVFX(AttachedTrailVFX);
	TWeakObjectPtr<UWorld> WeakWorld(World);
	const TSharedRef<FTimerHandle> DashTimerHandle = MakeShared<FTimerHandle>();
	const float UpdateInterval = FMath::Max(0.001f, DashTravelUpdateInterval);
	const double StartTime = World->GetTimeSeconds();

	FTimerDelegate DashTickDelegate = FTimerDelegate::CreateLambda(
		[WeakCharacter, WeakSkill, WeakActiveSkillComponent, WeakTrailVFX, DashTimerHandle, StartLocation,
			TargetLocation, DashDirection, DashRotation, SlotIndex, DamageMultiplier, TravelDuration, StartTime,
			WeakWorld]()
		{
			AMA_CharacterBase* StrongCharacter = WeakCharacter.Get();
			const UMA_ActiveSkill_DashSlash* StrongSkill = WeakSkill.Get();
			if (!StrongCharacter || !StrongSkill)
			{
				if (UNiagaraComponent* StrongTrailVFX = WeakTrailVFX.Get())
				{
					StrongTrailVFX->Deactivate();
				}
				if (UWorld* TimerWorld = WeakWorld.Get())
				{
					TimerWorld->GetTimerManager().ClearTimer(*DashTimerHandle);
				}
				return;
			}

			UWorld* StrongWorld = StrongCharacter->GetWorld();
			if (!StrongWorld)
			{
				if (UWorld* TimerWorld = WeakWorld.Get())
				{
					TimerWorld->GetTimerManager().ClearTimer(*DashTimerHandle);
				}
				return;
			}

			const float Elapsed = static_cast<float>(StrongWorld->GetTimeSeconds() - StartTime);
			const float Alpha = FMath::Clamp(Elapsed / TravelDuration, 0.f, 1.f);
			const FVector NewLocation = FMath::Lerp(StartLocation, TargetLocation, Alpha);

			StrongSkill->FaceDashDirection(StrongCharacter, DashDirection);
			FHitResult MoveHit;
			StrongCharacter->SetActorLocation(NewLocation, false, &MoveHit, ETeleportType::TeleportPhysics);

			if (Alpha < 1.f)
			{
				return;
			}

			StrongWorld->GetTimerManager().ClearTimer(*DashTimerHandle);

			const FVector EndLocation = StrongCharacter->GetActorLocation();
			if (!WeakTrailVFX.IsValid())
			{
				const FVector TrailLocation = (StartLocation + EndLocation) * 0.5f;
				StrongSkill->SpawnVFX(StrongCharacter, StrongSkill->TrailVFX, TrailLocation, DashRotation,
					StartLocation, EndLocation);
			}
			StrongSkill->SpawnVFX(StrongCharacter, StrongSkill->EndVFX, EndLocation, DashRotation,
				StartLocation, EndLocation);
			StrongSkill->ApplyPathDamage(StrongCharacter, StartLocation, EndLocation, DashDirection,
				WeakActiveSkillComponent.Get(), SlotIndex, DamageMultiplier);
			StrongSkill->DeactivateAttachedTrailVFX(StrongCharacter, WeakTrailVFX.Get());
		});

	World->GetTimerManager().SetTimer(*DashTimerHandle, DashTickDelegate, UpdateInterval, true, 0.f);
}

void UMA_ActiveSkill_DashSlash::ApplyPathDamage(AMA_CharacterBase* Character, const FVector& StartLocation,
	const FVector& EndLocation, const FVector& DashDirection, UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex, float DamageMultiplier) const
{
	if (!Character || DamageRadius <= 0.f)
	{
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return;
	}

	float DamageToApply = Damage;
	const AMA_PlayerStateBase* PlayerState = Character->GetMAPlayerState();
	if (PlayerState && DamagePlayerDamageMultiplier > 0.f)
	{
		DamageToApply += PlayerState->GetFinalStats().Damage * DamagePlayerDamageMultiplier;
	}

	const TSubclassOf<UDamageType> ResolvedDamageType = DamageTypeClass
		? DamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());

	if (PlayerState)
	{
		DamageToApply = PlayerState->ApplyDamageTypeScale(DamageToApply, ResolvedDamageType);
	}
	DamageToApply *= FMath::Max(0.f, DamageMultiplier);

	if (DamageToApply <= 0.f)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ActiveSkillDashSlashDamage), false, Character);
	QueryParams.AddIgnoredActor(Character);

	TArray<FHitResult> HitResults;
	const bool bHit = World->SweepMultiByObjectType(
		HitResults,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(DamageRadius),
		QueryParams
	);

	if (!bHit)
	{
		return;
	}

	TSet<AActor*> DamagedTargets;
	TArray<TWeakObjectPtr<AActor>> DamagedTargetRefs;
	AController* InstigatorController = Character->GetController();

	for (const FHitResult& Hit : HitResults)
	{
		AActor* Target = Hit.GetActor();
		if (!IsValid(Target) || DamagedTargets.Contains(Target))
		{
			continue;
		}

		if (!MADamageTargetPolicy::CanDamageTarget(Target, EMADamageTargetPolicy::PlayerProjectileTargets))
		{
			continue;
		}

		if (!Target->Implements<UMA_DamagableInterface>() || !IMA_DamagableInterface::Execute_IsAlive(Target))
		{
			continue;
		}

		DamagedTargets.Add(Target);

		FHitResult DamageHit = Hit;
		if (DamageHit.ImpactPoint.IsNearlyZero())
		{
			DamageHit.ImpactPoint = Target->GetActorLocation();
		}
		if (DamageHit.Location.IsNearlyZero())
		{
			DamageHit.Location = DamageHit.ImpactPoint;
		}

		UGameplayStatics::ApplyPointDamage(
			Target,
			DamageToApply,
			DashDirection,
			DamageHit,
			InstigatorController,
			Character,
			ResolvedDamageType
		);

		if (Target->IsA<AMA_AICharacterBase>())
		{
			DamagedTargetRefs.Add(Target);
		}
	}

	CheckCooldownResetFromDamagedTargets(ActiveSkillComponent, SlotIndex, DamagedTargetRefs);
}

void UMA_ActiveSkill_DashSlash::CheckCooldownResetFromDamagedTargets(
	UMA_ActiveSkillComponent* ActiveSkillComponent,
	int32 SlotIndex,
	const TArray<TWeakObjectPtr<AActor>>& DamagedTargets) const
{
	if (!ActiveSkillComponent || DamagedTargets.IsEmpty())
	{
		return;
	}

	if (HasDeadDashTarget(DamagedTargets))
	{
		QueueCooldownReset(ActiveSkillComponent, SlotIndex);
		return;
	}

	const float GraceDuration = FMath::Max(0.f, CooldownResetGraceDuration);
	if (GraceDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UWorld* World = ActiveSkillComponent->GetWorld();
	if (!World)
	{
		return;
	}

	TWeakObjectPtr<UMA_ActiveSkill_DashSlash> WeakSkill(const_cast<UMA_ActiveSkill_DashSlash*>(this));
	TWeakObjectPtr<UMA_ActiveSkillComponent> WeakActiveSkillComponent(ActiveSkillComponent);
	FTimerDelegate ResetCheckDelegate = FTimerDelegate::CreateLambda(
		[WeakSkill, WeakActiveSkillComponent, SlotIndex, DamagedTargets]()
		{
			const UMA_ActiveSkill_DashSlash* StrongSkill = WeakSkill.Get();
			UMA_ActiveSkillComponent* StrongActiveSkillComponent = WeakActiveSkillComponent.Get();
			if (!StrongSkill || !StrongActiveSkillComponent)
			{
				return;
			}

			if (StrongSkill->HasDeadDashTarget(DamagedTargets))
			{
				StrongSkill->QueueCooldownReset(StrongActiveSkillComponent, SlotIndex);
			}
		});

	FTimerHandle ResetCheckTimerHandle;
	World->GetTimerManager().SetTimer(ResetCheckTimerHandle, ResetCheckDelegate, GraceDuration, false);
}

void UMA_ActiveSkill_DashSlash::QueueCooldownReset(UMA_ActiveSkillComponent* ActiveSkillComponent, int32 SlotIndex) const
{
	if (!ActiveSkillComponent)
	{
		return;
	}

	UWorld* World = ActiveSkillComponent->GetWorld();
	if (!World)
	{
		if (ActiveSkillComponent->ResetSkillCooldown(SlotIndex))
		{
			ShowCooldownResetMessage(ActiveSkillComponent);
		}
		return;
	}

	TWeakObjectPtr<UMA_ActiveSkill_DashSlash> WeakSkill(const_cast<UMA_ActiveSkill_DashSlash*>(this));
	TWeakObjectPtr<UMA_ActiveSkillComponent> WeakActiveSkillComponent(ActiveSkillComponent);
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda(
		[WeakSkill, WeakActiveSkillComponent, SlotIndex]()
		{
			UMA_ActiveSkill_DashSlash* StrongSkill = WeakSkill.Get();
			UMA_ActiveSkillComponent* StrongActiveSkillComponent = WeakActiveSkillComponent.Get();
			if (!StrongSkill || !StrongActiveSkillComponent)
			{
				return;
			}

			if (StrongActiveSkillComponent->GetSkillInSlot(SlotIndex) == StrongSkill)
			{
				if (StrongActiveSkillComponent->ResetSkillCooldown(SlotIndex))
				{
					StrongSkill->ShowCooldownResetMessage(StrongActiveSkillComponent);
				}
			}
		}));
}

void UMA_ActiveSkill_DashSlash::ShowCooldownResetMessage(UMA_ActiveSkillComponent* ActiveSkillComponent) const
{
	if (!ActiveSkillComponent || CooldownResetMessage.IsEmpty())
	{
		return;
	}

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(ActiveSkillComponent->GetOwner());
	if (!Character)
	{
		return;
	}

	Character->ShowPlayerMessageImmediate(CooldownResetMessage, CooldownResetMessageColor);
}

bool UMA_ActiveSkill_DashSlash::HasDeadDashTarget(const TArray<TWeakObjectPtr<AActor>>& DamagedTargets) const
{
	for (const TWeakObjectPtr<AActor>& DamagedTarget : DamagedTargets)
	{
		AActor* Target = DamagedTarget.Get();
		if (!IsValid(Target))
		{
			return true;
		}

		if (Target->Implements<UMA_DamagableInterface>() && !IMA_DamagableInterface::Execute_IsAlive(Target))
		{
			return true;
		}
	}

	return false;
}

UNiagaraComponent* UMA_ActiveSkill_DashSlash::SpawnAttachedTrailVFX(AMA_CharacterBase* Character,
	const FRotator& Rotation, const FVector& StartLocation, const FVector& EndLocation) const
{
	if (!Character || !TrailVFX)
	{
		return nullptr;
	}

	USkeletalMeshComponent* Mesh = Character->GetMesh();
	if (!Mesh)
	{
		return nullptr;
	}

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
		TrailVFX,
		Mesh,
		NAME_None,
		FVector::ZeroVector,
		Rotation,
		EAttachLocation::SnapToTarget,
		true,
		true,
		ENCPoolMethod::AutoRelease
	);

	if (!NiagaraComp)
	{
		return nullptr;
	}

	const FVector DashVector = EndLocation - StartLocation;
	NiagaraComp->SetRelativeScale3D(VFXScale);
	NiagaraComp->SetVariableVec3(TEXT("StartLocation"), StartLocation);
	NiagaraComp->SetVariableVec3(TEXT("EndLocation"), EndLocation);
	NiagaraComp->SetVariableVec3(TEXT("DashDirection"), DashVector.GetSafeNormal());
	NiagaraComp->SetVariableFloat(TEXT("Distance"), DashVector.Size());
	return NiagaraComp;
}

void UMA_ActiveSkill_DashSlash::DeactivateAttachedTrailVFX(AMA_CharacterBase* Character,
	UNiagaraComponent* TrailComponent) const
{
	if (!Character || !TrailComponent)
	{
		return;
	}

	if (TrailVFXDeactivateDelay <= 0.f)
	{
		TrailComponent->Deactivate();
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		TrailComponent->Deactivate();
		return;
	}

	TWeakObjectPtr<UNiagaraComponent> WeakTrailComponent(TrailComponent);
	FTimerDelegate DeactivateDelegate = FTimerDelegate::CreateLambda([WeakTrailComponent]()
	{
		if (UNiagaraComponent* StrongTrailComponent = WeakTrailComponent.Get())
		{
			StrongTrailComponent->Deactivate();
		}
	});

	FTimerHandle DeactivateTimerHandle;
	World->GetTimerManager().SetTimer(DeactivateTimerHandle, DeactivateDelegate, TrailVFXDeactivateDelay, false);
}

void UMA_ActiveSkill_DashSlash::SpawnVFX(AMA_CharacterBase* Character, UNiagaraSystem* System,
	const FVector& Location, const FRotator& Rotation, const FVector& StartLocation, const FVector& EndLocation) const
{
	if (!Character || !System)
	{
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return;
	}

	UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World,
		System,
		Location,
		Rotation,
		VFXScale,
		true,
		true,
		ENCPoolMethod::AutoRelease
	);

	if (!NiagaraComp)
	{
		return;
	}

	const FVector DashVector = EndLocation - StartLocation;
	NiagaraComp->SetVariableVec3(TEXT("StartLocation"), StartLocation);
	NiagaraComp->SetVariableVec3(TEXT("EndLocation"), EndLocation);
	NiagaraComp->SetVariableVec3(TEXT("DashDirection"), DashVector.GetSafeNormal());
	NiagaraComp->SetVariableFloat(TEXT("Distance"), DashVector.Size());
}
