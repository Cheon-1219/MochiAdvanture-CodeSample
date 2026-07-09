#include "Player/Dodge/MA_LightningDodgeSkill.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameplayTagContainer.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "Player/Effects/MA_GhostMeshActor.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_DamageTargetPolicy.h"

bool UMA_LightningDodgeSkill::CanActivate(const AMA_CharacterBase* Character,
	const UMA_DodgeComponent* DodgeComponent, const FMADodgeInputContext& InputContext) const
{
	return Super::CanActivate(Character, DodgeComponent, InputContext)
		&& InputContext.bHasMoveWorldDir
		&& !InputContext.MoveWorldDir.IsNearlyZero();
}

bool UMA_LightningDodgeSkill::Activate(AMA_CharacterBase* Character, UMA_DodgeComponent* DodgeComponent,
	const FMADodgeInputContext& InputContext)
{
	if (!CanActivate(Character, DodgeComponent, InputContext))
	{
		return false;
	}

	FVector DodgeWorldDir = InputContext.MoveWorldDir;
	DodgeWorldDir.Z = 0.f;
	DodgeWorldDir = DodgeWorldDir.GetSafeNormal();
	if (DodgeWorldDir.IsNearlyZero())
	{
		return false;
	}

	const FVector StartLocation = Character->GetActorLocation();
	FVector TargetLocation = StartLocation;
	if (!ResolveTargetLocation(Character, DodgeWorldDir, TargetLocation))
	{
		return false;
	}

	if (FVector::DistSquared2D(StartLocation, TargetLocation) < FMath::Square(MinTravelDistance))
	{
		return false;
	}

	SpawnStartGhost(Character);
	SpawnVFX(Character, StartVFX, StartLocation, DodgeWorldDir.Rotation(), StartLocation, TargetLocation);

	PlayDodgeSkillSFX(Character);
	ApplyTimedDodgeTags(Character);

	FHitResult MoveHit;
	Character->SetActorLocation(TargetLocation, false, &MoveHit, ETeleportType::TeleportPhysics);
	const FVector EndLocation = Character->GetActorLocation();

	const FVector TrailLocation = (StartLocation + EndLocation) * 0.5f;
	SpawnVFX(Character, TrailVFX, TrailLocation, DodgeWorldDir.Rotation(), StartLocation, EndLocation);
	SpawnVFX(Character, EndVFX, EndLocation, DodgeWorldDir.Rotation(), StartLocation, EndLocation);
	ApplyArrivalDamage(Character, EndLocation);

	return true;
}

bool UMA_LightningDodgeSkill::ResolveTargetLocation(AMA_CharacterBase* Character, FVector DodgeWorldDir,
	FVector& OutTargetLocation) const
{
	if (!Character)
	{
		return false;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return false;
	}

	const float Distance = DistanceAtBaseSpeed * ComputeMaxSpeedDistanceScale(Character);
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const FVector StartLocation = Character->GetActorLocation();
	const FVector DesiredLocation = StartLocation + DodgeWorldDir * Distance;

	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	if (!Capsule)
	{
		OutTargetLocation = DesiredLocation;
		return true;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LightningDodge), false, Character);
	QueryParams.AddIgnoredActor(Character);

	const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(
		Capsule->GetScaledCapsuleRadius(),
		Capsule->GetScaledCapsuleHalfHeight()
	);

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		StartLocation,
		DesiredLocation,
		MACollisionChannels::PlayerCharacter,
		QueryParams
	);

	FVector CandidateLocation = DesiredLocation;
	if (bHit && Hit.bBlockingHit)
	{
		const float AllowedDistance = FMath::Max(0.f, Hit.Distance - WallStopOffset);
		CandidateLocation = StartLocation + DodgeWorldDir * AllowedDistance;
	}

	return ResolveSafeTargetLocation(Character, StartLocation, DodgeWorldDir, CandidateLocation, CapsuleShape,
		QueryParams, OutTargetLocation);
}

bool UMA_LightningDodgeSkill::ResolveSafeTargetLocation(AMA_CharacterBase* Character, const FVector& StartLocation,
	FVector DodgeWorldDir, const FVector& CandidateLocation, const FCollisionShape& CapsuleShape,
	const FCollisionQueryParams& QueryParams, FVector& OutTargetLocation) const
{
	if (!Character)
	{
		return false;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return false;
	}

	const float CandidateDistance = FVector::Dist2D(StartLocation, CandidateLocation);
	const int32 AttemptCount = FMath::Max(0, SafeTargetBackstepAttempts);
	const float BackstepDistance = FMath::Max(0.f, SafeTargetBackstepDistance);

	for (int32 AttemptIndex = 0; AttemptIndex <= AttemptCount; ++AttemptIndex)
	{
		const float Backstep = BackstepDistance * AttemptIndex;
		const float TestDistance = FMath::Max(0.f, CandidateDistance - Backstep);
		FVector TestLocation = StartLocation + DodgeWorldDir * TestDistance;
		TestLocation.Z = CandidateLocation.Z;

		const bool bBlocked = World->OverlapBlockingTestByChannel(
			TestLocation,
			FQuat::Identity,
			MACollisionChannels::PlayerCharacter,
			CapsuleShape,
			QueryParams
		);

		if (!bBlocked)
		{
			OutTargetLocation = TestLocation;
			return true;
		}
	}

	return false;
}

void UMA_LightningDodgeSkill::ApplyTimedDodgeTags(AMA_CharacterBase* Character) const
{
	if (!Character)
	{
		return;
	}

	static const FGameplayTag DodgeActionTag = FGameplayTag::RequestGameplayTag(TEXT("State.Action.Dodge"));
	static const FGameplayTag CantAttackDodgingTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantAttack.Dodging"));
	static const FGameplayTag CantDodgeDodgingTag = FGameplayTag::RequestGameplayTag(TEXT("State.CC.CantDodge.Dodging"));
	static const FGameplayTag DodgeImmuneTag = FGameplayTag::RequestGameplayTag(TEXT("State.Immune.Damage.Dodge"));

	Character->AddRuntimeTag(DodgeActionTag);
	Character->AddRuntimeTag(CantAttackDodgingTag);
	Character->AddRuntimeTag(CantDodgeDodgingTag);
	Character->AddRuntimeTag(DodgeImmuneTag);

	if (ActiveDuration <= 0.f)
	{
		Character->RemoveRuntimeTag(DodgeActionTag);
		Character->RemoveRuntimeTag(CantAttackDodgingTag);
		Character->RemoveRuntimeTag(CantDodgeDodgingTag);
		Character->RemoveRuntimeTag(DodgeImmuneTag);
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		Character->RemoveRuntimeTag(DodgeActionTag);
		Character->RemoveRuntimeTag(CantAttackDodgingTag);
		Character->RemoveRuntimeTag(CantDodgeDodgingTag);
		Character->RemoveRuntimeTag(DodgeImmuneTag);
		return;
	}

	TWeakObjectPtr<AMA_CharacterBase> WeakCharacter(Character);
	FTimerDelegate ClearTagsDelegate = FTimerDelegate::CreateLambda([WeakCharacter]()
	{
		AMA_CharacterBase* StrongCharacter = WeakCharacter.Get();
		if (!StrongCharacter)
		{
			return;
		}

		StrongCharacter->RemoveRuntimeTag(DodgeActionTag);
		StrongCharacter->RemoveRuntimeTag(CantAttackDodgingTag);
		StrongCharacter->RemoveRuntimeTag(CantDodgeDodgingTag);
		StrongCharacter->RemoveRuntimeTag(DodgeImmuneTag);
	});

	FTimerHandle ClearTagsTimerHandle;
	World->GetTimerManager().SetTimer(ClearTagsTimerHandle, ClearTagsDelegate, ActiveDuration, false);
}

void UMA_LightningDodgeSkill::ApplyArrivalDamage(AMA_CharacterBase* Character, const FVector& Location) const
{
	if (!bApplyArrivalDamage || !Character || ArrivalDamageRadius <= 0.f)
	{
		return;
	}

	UWorld* World = Character->GetWorld();
	if (!World)
	{
		return;
	}

	float Damage = ArrivalDamage;
	const AMA_PlayerStateBase* PlayerState = Character->GetMAPlayerState();
	if (PlayerState && ArrivalDamagePlayerDamageMultiplier > 0.f)
	{
		Damage += PlayerState->GetFinalStats().Damage * ArrivalDamagePlayerDamageMultiplier;
	}

	const TSubclassOf<UDamageType> ResolvedDamageType = ArrivalDamageTypeClass
		? ArrivalDamageTypeClass
		: TSubclassOf<UDamageType>(UDamageType::StaticClass());

	if (PlayerState)
	{
		Damage = PlayerState->ApplyDamageTypeScale(Damage, ResolvedDamageType);
	}

	if (Damage <= 0.f)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LightningDodgeArrivalDamage), false, Character);
	QueryParams.AddIgnoredActor(Character);

	TArray<FOverlapResult> OverlapResults;
	const bool bHit = World->OverlapMultiByObjectType(
		OverlapResults,
		Location,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(ArrivalDamageRadius),
		QueryParams
	);

	if (!bHit)
	{
		return;
	}

	TSet<AActor*> DamagedTargets;
	AController* InstigatorController = Character->GetController();

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* Target = Result.GetActor();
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

		const FVector ShotDirection = (Target->GetActorLocation() - Location).GetSafeNormal();
		FHitResult HitResult;
		HitResult.ImpactPoint = Target->GetActorLocation();
		HitResult.Location = HitResult.ImpactPoint;

		UGameplayStatics::ApplyPointDamage(
			Target,
			Damage,
			ShotDirection,
			HitResult,
			InstigatorController,
			Character,
			ResolvedDamageType
		);
	}
}

void UMA_LightningDodgeSkill::SpawnStartGhost(AMA_CharacterBase* Character) const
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

	if (Ghost)
	{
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
}

void UMA_LightningDodgeSkill::SpawnVFX(AMA_CharacterBase* Character, UNiagaraSystem* System,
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

	const FVector DodgeVector = EndLocation - StartLocation;
	NiagaraComp->SetVariableVec3(TEXT("StartLocation"), StartLocation);
	NiagaraComp->SetVariableVec3(TEXT("EndLocation"), EndLocation);
	NiagaraComp->SetVariableVec3(TEXT("DodgeDirection"), DodgeVector.GetSafeNormal());
	NiagaraComp->SetVariableFloat(TEXT("Distance"), DodgeVector.Size());
}
