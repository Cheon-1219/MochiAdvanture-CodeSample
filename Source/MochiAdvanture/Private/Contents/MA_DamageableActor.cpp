#include "Contents/MA_DamageableActor.h"

#include "Algo/Sort.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Player/MA_CharacterBase.h"
#include "Utility/MA_CollisionChannels.h"

AMA_DamageableActor::AMA_DamageableActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	SetRootComponent(BoxCollision);
	BoxCollision->SetCollisionProfileName(TEXT("DamageableObject"));
	BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BoxCollision->SetGenerateOverlapEvents(true);
	BoxCollision->SetSimulatePhysics(false);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(BoxCollision);
	MeshComponent->SetCollisionProfileName(TEXT("NoCollision"));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetSimulatePhysics(false);
}

void AMA_DamageableActor::BeginPlay()
{
	Super::BeginPlay();

	if (BoxCollision)
	{
		BoxCollision->OnComponentHit.RemoveDynamic(this, &AMA_DamageableActor::HandlePhysicsHit);
		BoxCollision->OnComponentHit.AddDynamic(this, &AMA_DamageableActor::HandlePhysicsHit);
		BoxCollision->SetNotifyRigidBodyCollision(bBreakOnPlayerHit);
	}

	ApplyPhysicsSimulationOption();
	ResetHealth();
	InitializeDynamicMaterials();
	WarningBaseScale = GetActorScale3D();
}

void AMA_DamageableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPhysicsSimulationOption();
}

void AMA_DamageableActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateWarningEffect(DeltaTime);
	UpdateSupportPhysics(DeltaTime);

	if (!bWarningEffectActive && !bSupportPhysicsActive)
	{
		SetActorTickEnabled(false);
	}
}

float AMA_DamageableActor::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageAmount <= 0.f || (bHealthDepleted && !bCanReceiveDamageAfterHealthDepleted))
	{
		return 0.f;
	}

	const float AppliedDamage = bHealthDepleted ? DamageAmount : FMath::Min(Health, DamageAmount);
	Health = FMath::Max(0.f, Health - DamageAmount);

	if (DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
	{
		LastDamageFractureImpulseParams = MakeRadialFractureImpulseParams(GetActorLocation(), EventInstigator, DamageCauser);
	}
	else
	{
		LastDamageFractureImpulseParams = MakeDirectionalFractureImpulseParams(DamageEvent, EventInstigator, DamageCauser);
	}
	ApplyDamageImpulse(DamageEvent, DamageCauser);

	HandleDamageReceived(AppliedDamage, Health, MaxHealth, EventInstigator, DamageCauser);
	OnDamageReceived(AppliedDamage, Health, MaxHealth, EventInstigator, DamageCauser);

	if (Health <= 0.f && !bHealthDepleted)
	{
		bHealthDepleted = true;
		HandleHealthDepleted(EventInstigator, DamageCauser);
		OnHealthDepleted(EventInstigator, DamageCauser);
	}

	Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);
	return AppliedDamage;
}

bool AMA_DamageableActor::IsAlive_Implementation() const
{
	return !bHealthDepleted;
}

void AMA_DamageableActor::HandleRoomTransitionCleanup_Implementation()
{
	Destroy();
}

void AMA_DamageableActor::HandleRoomClearCleanup_Implementation()
{
}

void AMA_DamageableActor::ResetHealth()
{
	SetLifeSpan(0.f);
	MaxHealth = FMath::Max(0.f, MaxHealth);
	Health = MaxHealth;
	bHealthDepleted = Health <= 0.f;
	bBroken = false;
	bFallBreakHandled = false;
	StopSupportPhysicsMonitoring(false);

	if (ActiveFracturedGeometryCollectionComponent)
	{
		ActiveFracturedGeometryCollectionComponent->DestroyComponent();
		ActiveFracturedGeometryCollectionComponent = nullptr;
	}

	if (BoxCollision)
	{
		BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		BoxCollision->SetGenerateOverlapEvents(true);
		BoxCollision->SetNotifyRigidBodyCollision(bBreakOnPlayerHit);
	}
	ApplyPhysicsSimulationOption();

	if (MeshComponent)
	{
		MeshComponent->SetVisibility(true, true);
	}
}

void AMA_DamageableActor::HandleDamageReceived(float DamageAmount, float CurrentHealth, float InMaxHealth, AController* EventInstigator, AActor* DamageCauser)
{
}

void AMA_DamageableActor::HandleHealthDepleted(AController* EventInstigator, AActor* DamageCauser)
{
	if (!bBreakOnHealthDepleted)
	{
		return;
	}

	BreakApart(EventInstigator, DamageCauser, LastDamageFractureImpulseParams);
}

void AMA_DamageableActor::StartWarningEffect(float Duration)
{
	if (Duration <= 0.f)
	{
		return;
	}

	InitializeDynamicMaterials();
	WarningBaseScale = GetActorScale3D();
	WarningDuration = Duration;
	WarningElapsed = 0.f;
	bWarningEffectActive = true;
	SetActorTickEnabled(true);
}

void AMA_DamageableActor::StopWarningEffect(bool bResetScale)
{
	bWarningEffectActive = false;
	WarningElapsed = 0.f;

	if (bResetScale)
	{
		SetActorScale3D(WarningBaseScale);
		for (UMaterialInstanceDynamic* DynamicMaterial : DynamicMaterials)
		{
			if (DynamicMaterial)
			{
				DynamicMaterial->SetScalarParameterValue(WarningAlphaParameterName, WarningStartAlpha);
			}
		}
	}
}

void AMA_DamageableActor::InitializeDynamicMaterials()
{
	if (!MeshComponent)
	{
		return;
	}

	if (!DynamicMaterials.IsEmpty())
	{
		return;
	}

	DynamicMaterials.Empty();
	const int32 MaterialCount = MeshComponent->GetNumMaterials();
	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		UMaterialInterface* Material = MeshComponent->GetMaterial(Index);
		if (!Material)
		{
			continue;
		}

		UMaterialInstanceDynamic* DynamicMaterial = MeshComponent->CreateDynamicMaterialInstance(Index, Material);
		if (DynamicMaterial)
		{
			DynamicMaterials.Add(DynamicMaterial);
		}
	}
}

void AMA_DamageableActor::ApplyPhysicsSimulationOption()
{
	if (BoxCollision)
	{
		BoxCollision->SetSimulatePhysics(bEnablePhysicsSimulation);
	}
}

void AMA_DamageableActor::ApplyDamageImpulse(const FDamageEvent& DamageEvent, AActor* DamageCauser)
{
	if (!bEnablePhysicsSimulation || DamageImpulseStrength <= 0.f || !BoxCollision || !BoxCollision->IsSimulatingPhysics())
	{
		return;
	}

	FVector ImpulseDirection = FVector::ZeroVector;
	FVector ImpulseLocation = BoxCollision->GetComponentLocation();

	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamageEvent = static_cast<const FPointDamageEvent&>(DamageEvent);
		ImpulseDirection = PointDamageEvent.ShotDirection.GetSafeNormal();
		if (!PointDamageEvent.HitInfo.ImpactPoint.IsNearlyZero())
		{
			ImpulseLocation = PointDamageEvent.HitInfo.ImpactPoint;
		}
	}

	if (ImpulseDirection.IsNearlyZero() && IsValid(DamageCauser))
	{
		ImpulseDirection = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal();
	}

	if (ImpulseDirection.IsNearlyZero())
	{
		return;
	}

	ImpulseDirection.Z = 0.f;
	if (ImpulseDirection.IsNearlyZero())
	{
		return;
	}

	const FVector HorizontalDirection = ImpulseDirection.GetSafeNormal2D();
	ImpulseDirection = FVector(HorizontalDirection.X, HorizontalDirection.Y, DamageImpulseUpwardRatio).GetSafeNormal();

	BoxCollision->AddImpulseAtLocation(ImpulseDirection * DamageImpulseStrength, ImpulseLocation);
}

void AMA_DamageableActor::BreakApart(AController* EventInstigator, AActor* DamageCauser, const FMA_FractureImpulseParams& ImpulseParams)
{
	if (bBroken)
	{
		return;
	}

	bBroken = true;
	StopSupportPhysicsMonitoring(false);
	StopWarningEffect(true);
	WakeSupportedDamageablesAbove();

	UGeometryCollectionComponent* FracturedComponent = CreateFracturedGeometryCollectionComponent();
	ApplyFractureImpulseToComponent(FracturedComponent, ImpulseParams);

	PlayBreakVFX();
	PlayBreakSFX();

	if (bHideOriginalOnBreak || bDisableCollisionOnBreak)
	{
		DisableOriginalAfterBreak();
	}

	OnBroken(FracturedComponent, EventInstigator, DamageCauser);

	if (bDestroyAfterBreak)
	{
		ScheduleDestroyAfterBreak();
	}
}

FMA_FractureImpulseParams AMA_DamageableActor::MakeDirectionalFractureImpulseParams(const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) const
{
	FMA_FractureImpulseParams ImpulseParams;
	ImpulseParams.Origin = GetActorLocation();
	ImpulseParams.Direction = FVector::ForwardVector;
	ImpulseParams.Strength = FractureImpulseStrength;
	ImpulseParams.Radius = FractureRadialImpulseRadius;
	ImpulseParams.bUseRadialImpulse = false;
	ImpulseParams.DamageCauser = DamageCauser;
	ImpulseParams.EventInstigator = EventInstigator;

	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamageEvent = static_cast<const FPointDamageEvent&>(DamageEvent);
		if (!PointDamageEvent.HitInfo.ImpactPoint.IsNearlyZero())
		{
			ImpulseParams.Origin = PointDamageEvent.HitInfo.ImpactPoint;
		}

		ImpulseParams.Direction = PointDamageEvent.ShotDirection.GetSafeNormal();
	}
	if (ImpulseParams.Direction.IsNearlyZero() && IsValid(DamageCauser))
	{
		ImpulseParams.Direction = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal();
	}

	if (ImpulseParams.Direction.IsNearlyZero())
	{
		ImpulseParams.Direction = GetActorForwardVector();
	}

	FVector HorizontalDirection = ImpulseParams.Direction;
	HorizontalDirection.Z = 0.f;
	ImpulseParams.Direction = FVector(HorizontalDirection.GetSafeNormal2D().X, HorizontalDirection.GetSafeNormal2D().Y, FractureImpulseUpwardRatio).GetSafeNormal();
	if (ImpulseParams.Direction.IsNearlyZero())
	{
		ImpulseParams.Direction = FVector::UpVector;
	}

	return ImpulseParams;
}

FMA_FractureImpulseParams AMA_DamageableActor::MakeRadialFractureImpulseParams(const FVector& Origin, AController* EventInstigator, AActor* DamageCauser) const
{
	FMA_FractureImpulseParams ImpulseParams;
	ImpulseParams.Origin = Origin;
	ImpulseParams.Direction = FVector::UpVector;
	ImpulseParams.Strength = FractureImpulseStrength;
	ImpulseParams.Radius = FractureRadialImpulseRadius;
	ImpulseParams.bUseRadialImpulse = true;
	ImpulseParams.DamageCauser = DamageCauser;
	ImpulseParams.EventInstigator = EventInstigator;
	return ImpulseParams;
}

void AMA_DamageableActor::DisableOriginalAfterBreak()
{
	if (bHideOriginalOnBreak)
	{
		if (MeshComponent)
		{
			MeshComponent->SetVisibility(false, true);
		}
	}

	if (bDisableCollisionOnBreak)
	{
		if (BoxCollision)
		{
			BoxCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			BoxCollision->SetGenerateOverlapEvents(false);
			BoxCollision->SetNotifyRigidBodyCollision(false);
			BoxCollision->SetSimulatePhysics(false);
		}
	}
}

void AMA_DamageableActor::WakePhysicsForSupportLoss()
{
	if (bBroken || bHealthDepleted || !BoxCollision)
	{
		return;
	}

	if (!BoxCollision->IsSimulatingPhysics())
	{
		bEnablePhysicsSimulation = true;
		BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		BoxCollision->SetGenerateOverlapEvents(true);
		BoxCollision->SetSimulatePhysics(true);
	}

	BoxCollision->SetNotifyRigidBodyCollision(true);
	BoxCollision->WakeAllRigidBodies();

	LastPhysicsVelocity = BoxCollision->GetPhysicsLinearVelocity();
	PhysicsLowSpeedElapsed = 0.f;
	bSupportPhysicsActive = true;
	bFallBreakHandled = false;
	SetActorTickEnabled(true);

	WakeSupportedDamageablesAbove();
}

void AMA_DamageableActor::WakeSupportedDamageablesAbove() const
{
	if (!bWakeSupportedDamageablesOnBreak || !BoxCollision || SupportWakeHeight <= 0.f || MaxSupportWakeCount <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FBox SourceBounds = BoxCollision->Bounds.GetBox();
	if (!SourceBounds.IsValid)
	{
		return;
	}

	const FVector SourceExtent = SourceBounds.GetExtent();
	const FVector QueryExtent(
		SourceExtent.X + SupportWakeHorizontalPadding,
		SourceExtent.Y + SupportWakeHorizontalPadding,
		SupportWakeHeight * 0.5f
	);
	const FVector QueryCenter(
		SourceBounds.GetCenter().X,
		SourceBounds.GetCenter().Y,
		SourceBounds.Max.Z + QueryExtent.Z
	);

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	TArray<FOverlapResult> OverlapResults;
	World->OverlapMultiByObjectType(
		OverlapResults,
		QueryCenter,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeBox(QueryExtent),
		QueryParams
	);

	TArray<FOverlapResult> EmbeddedOverlapResults;
	World->OverlapMultiByObjectType(
		EmbeddedOverlapResults,
		SourceBounds.GetCenter(),
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeBox(SourceExtent),
		QueryParams
	);
	OverlapResults.Append(EmbeddedOverlapResults);

	TArray<AMA_DamageableActor*> Candidates;
	for (const FOverlapResult& Result : OverlapResults)
	{
		AMA_DamageableActor* Candidate = Cast<AMA_DamageableActor>(Result.GetActor());
		if (!Candidate || Candidate == this || Candidate->bBroken || Candidate->bHealthDepleted || !Candidate->BoxCollision)
		{
			continue;
		}

		if (Candidate->BoxCollision->IsSimulatingPhysics())
		{
			continue;
		}

		const FBox CandidateBounds = Candidate->BoxCollision->Bounds.GetBox();
		if (!CandidateBounds.IsValid)
		{
			continue;
		}

		const float BottomGap = CandidateBounds.Min.Z - SourceBounds.Max.Z;
		const bool bEmbeddedInSourceBounds = CandidateBounds.Intersect(SourceBounds);
		if (!bEmbeddedInSourceBounds && (BottomGap < -SupportWakeMaxBottomZGap || BottomGap > SupportWakeMaxBottomZGap))
		{
			continue;
		}

		Candidates.AddUnique(Candidate);
	}

	Algo::Sort(Candidates, [](const AMA_DamageableActor* A, const AMA_DamageableActor* B)
	{
		return A->BoxCollision->Bounds.GetBox().Min.Z < B->BoxCollision->Bounds.GetBox().Min.Z;
	});

	const int32 WakeCount = FMath::Min(MaxSupportWakeCount, Candidates.Num());
	for (int32 Index = 0; Index < WakeCount; ++Index)
	{
		if (IsValid(Candidates[Index]))
		{
			Candidates[Index]->WakePhysicsForSupportLoss();
		}
	}
}

void AMA_DamageableActor::UpdateSupportPhysics(float DeltaTime)
{
	if (!bSupportPhysicsActive || !BoxCollision)
	{
		return;
	}

	if (!BoxCollision->IsSimulatingPhysics())
	{
		StopSupportPhysicsMonitoring(false);
		return;
	}

	LastPhysicsVelocity = BoxCollision->GetPhysicsLinearVelocity();

	if (PhysicsAutoSleepDelay <= 0.f)
	{
		return;
	}

	const float Speed = LastPhysicsVelocity.Size();
	if (Speed <= PhysicsAutoSleepSpeedThreshold)
	{
		PhysicsLowSpeedElapsed += DeltaTime;
	}
	else
	{
		PhysicsLowSpeedElapsed = 0.f;
	}

	if (PhysicsLowSpeedElapsed >= PhysicsAutoSleepDelay)
	{
		StopSupportPhysicsMonitoring(true);
	}
}

void AMA_DamageableActor::StopSupportPhysicsMonitoring(bool bDisablePhysics)
{
	bSupportPhysicsActive = false;
	PhysicsLowSpeedElapsed = 0.f;
	LastPhysicsVelocity = FVector::ZeroVector;

	if (BoxCollision)
	{
		BoxCollision->SetNotifyRigidBodyCollision(bBreakOnPlayerHit);
		if (bDisablePhysics)
		{
			BoxCollision->SetSimulatePhysics(false);
			bEnablePhysicsSimulation = false;
		}
	}
}

void AMA_DamageableActor::HandlePhysicsHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bBreakOnPlayerHit && !bBroken && !bHealthDepleted && HitComponent == BoxCollision && Cast<AMA_CharacterBase>(OtherActor))
	{
		FPointDamageEvent PlayerHitDamageEvent;
		PlayerHitDamageEvent.HitInfo = Hit;
		PlayerHitDamageEvent.ShotDirection = IsValid(OtherActor)
			? (GetActorLocation() - OtherActor->GetActorLocation()).GetSafeNormal()
			: FVector::ZeroVector;

		TakeDamage(MaxHealth > 0.f ? MaxHealth : Health, PlayerHitDamageEvent, nullptr, OtherActor);
		return;
	}

	if (!bBreakOnFallImpact || !bSupportPhysicsActive || bFallBreakHandled || bBroken || bHealthDepleted || HitComponent != BoxCollision)
	{
		return;
	}

	const float DownwardSpeed = FMath::Max(0.f, -LastPhysicsVelocity.Z);
	const bool bSpeedBreaks = DownwardSpeed >= FallBreakDownwardSpeedThreshold;
	const bool bImpulseBreaks = FallBreakImpulseThreshold > 0.f && NormalImpulse.Size() >= FallBreakImpulseThreshold;
	if (!bSpeedBreaks && !bImpulseBreaks)
	{
		return;
	}

	bFallBreakHandled = true;

	FPointDamageEvent FallDamageEvent;
	FallDamageEvent.HitInfo = Hit;
	FallDamageEvent.ShotDirection = LastPhysicsVelocity.GetSafeNormal();

	TakeDamage(MaxHealth > 0.f ? MaxHealth : Health, FallDamageEvent, nullptr, IsValid(OtherActor) ? OtherActor : this);
}

UGeometryCollectionComponent* AMA_DamageableActor::CreateFracturedGeometryCollectionComponent()
{
	if (!FracturedGeometryCollection)
	{
		return nullptr;
	}

	if (ActiveFracturedGeometryCollectionComponent)
	{
		ActiveFracturedGeometryCollectionComponent->DestroyComponent();
		ActiveFracturedGeometryCollectionComponent = nullptr;
	}

	ActiveFracturedGeometryCollectionComponent = NewObject<UGeometryCollectionComponent>(this);
	if (!ActiveFracturedGeometryCollectionComponent)
	{
		return nullptr;
	}

	ActiveFracturedGeometryCollectionComponent->SetMobility(EComponentMobility::Movable);
	ActiveFracturedGeometryCollectionComponent->SetupAttachment(GetRootComponent());
	const FTransform SourceTransform = MeshComponent ? MeshComponent->GetComponentTransform() : GetActorTransform();
	ActiveFracturedGeometryCollectionComponent->SetWorldTransform(FracturedGeometryCollectionRelativeTransform * SourceTransform);
	ActiveFracturedGeometryCollectionComponent->SetCollisionProfileName(FracturedGeometryCollectionCollisionProfileName);
	ActiveFracturedGeometryCollectionComponent->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	ActiveFracturedGeometryCollectionComponent->SetGenerateOverlapEvents(false);
	ActiveFracturedGeometryCollectionComponent->SetSimulatePhysics(true);
	ActiveFracturedGeometryCollectionComponent->SetRestCollection(FracturedGeometryCollection);
	ActiveFracturedGeometryCollectionComponent->EnableClustering = false;

	AddInstanceComponent(ActiveFracturedGeometryCollectionComponent);
	ActiveFracturedGeometryCollectionComponent->RegisterComponent();
	ActiveFracturedGeometryCollectionComponent->WakeAllRigidBodies();

	return ActiveFracturedGeometryCollectionComponent;
}

void AMA_DamageableActor::ApplyFractureImpulseToComponent(UGeometryCollectionComponent* FracturedComponent, const FMA_FractureImpulseParams& ImpulseParams) const
{
	if (!FracturedComponent || ImpulseParams.Strength <= 0.f)
	{
		return;
	}

	FracturedComponent->WakeAllRigidBodies();

	if (ImpulseParams.bUseRadialImpulse)
	{
		FracturedComponent->AddRadialImpulse(
			ImpulseParams.Origin,
			ImpulseParams.Radius,
			ImpulseParams.Strength,
			ERadialImpulseFalloff::RIF_Linear,
			false
		);
		return;
	}

	FVector ImpulseDirection = ImpulseParams.Direction.GetSafeNormal();
	if (ImpulseDirection.IsNearlyZero())
	{
		ImpulseDirection = (GetActorLocation() - ImpulseParams.Origin).GetSafeNormal();
	}

	if (!ImpulseDirection.IsNearlyZero())
	{
		const FVector DirectionalBurstOrigin = ImpulseParams.Origin - ImpulseDirection * (ImpulseParams.Radius * 0.5f);

		FracturedComponent->AddRadialImpulse(
			DirectionalBurstOrigin,
			ImpulseParams.Radius,
			ImpulseParams.Strength,
			ERadialImpulseFalloff::RIF_Linear,
			false
		);
		FracturedComponent->AddImpulseAtLocation(ImpulseDirection * ImpulseParams.Strength, ImpulseParams.Origin);
	}
}

void AMA_DamageableActor::PlayBreakVFX() const
{
	if (!BreakVFX)
	{
		return;
	}

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		BreakVFX,
		GetActorLocation(),
		GetActorRotation(),
		BreakVFXScale,
		true,
		true,
		ENCPoolMethod::AutoRelease
	);
}

void AMA_DamageableActor::PlayBreakSFX() const
{
	if (BreakSFX)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BreakSFX, GetActorLocation());
	}
}

void AMA_DamageableActor::ScheduleDestroyAfterBreak()
{
	SetLifeSpan(FMath::Max(DestroyDelayAfterBreak, 0.01f));
}

void AMA_DamageableActor::UpdateWarningEffect(float DeltaTime)
{
	if (!bWarningEffectActive)
	{
		return;
	}

	WarningElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(WarningElapsed / WarningDuration, 0.f, 1.f);

	SetActorScale3D(FMath::Lerp(WarningBaseScale, WarningBaseScale * WarningTargetScaleMultiplier, Alpha));

	const float CurrentWarningAlpha = FMath::Lerp(WarningStartAlpha, WarningTargetAlpha, Alpha);
	for (UMaterialInstanceDynamic* DynamicMaterial : DynamicMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetVectorParameterValue(WarningColorParameterName, WarningTargetColor);
			DynamicMaterial->SetScalarParameterValue(WarningAlphaParameterName, CurrentWarningAlpha);
		}
	}

	if (Alpha >= 1.f)
	{
		bWarningEffectActive = false;
	}
}
