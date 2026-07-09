// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Projectile//MA_ProjectileBase.h"

#include "Components/AudioComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Player/Effects/MA_EffectBase.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"

namespace
{
	constexpr float ProjectileNiagaraScaleBaseMultiplier = 0.5f;
	const FName ProjectileNiagaraScaleParameterName(TEXT("Scale"));
	TMap<UNiagaraSystem*, bool> ProjectileNiagaraScaleParameterCache;

	FCollisionObjectQueryParams MABuildDamageObjectQueryParams(EMADamageTargetPolicy TargetPolicy)
	{
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

		switch (TargetPolicy)
		{
		case EMADamageTargetPolicy::EnemyProjectileTargets:
			ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
			break;
		case EMADamageTargetPolicy::PlayerProjectileTargets:
			ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);
			break;
		case EMADamageTargetPolicy::AllCharactersAndDamageable:
		default:
			ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
			ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::EnemyCharacter);
			break;
		}

		return ObjectQueryParams;
	}

	bool HasProjectileNiagaraScaleParameter(UNiagaraSystem* System)
	{
		if (!System)
		{
			return false;
		}

		if (const bool* bCached = ProjectileNiagaraScaleParameterCache.Find(System))
		{
			return *bCached;
		}

		TArray<FNiagaraVariable> ExposedParams;
		System->GetExposedParameters().GetParameters(ExposedParams);
		const bool bHasScaleParam = ExposedParams.ContainsByPredicate([](const FNiagaraVariable& Var)
		{
			const FString Name = Var.GetName().ToString();
			return Name == TEXT("User.Scale") || Name == TEXT("Scale");
		});

		ProjectileNiagaraScaleParameterCache.Add(System, bHasScaleParam);
		return bHasScaleParam;
	}
}

// Sets default values
AMA_ProjectileBase::AMA_ProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	SphereComponent = CreateDefaultSubobject<USphereComponent>("SphereComponent");
	SetRootComponent(SphereComponent);
	SphereComponent->SetCollisionProfileName(TEXT("PlayerProjectile"));
	
	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->SetUpdatedComponent(SphereComponent);
	
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("StaticMeshComponent");
	StaticMeshComponent->SetupAttachment(SphereComponent);
	StaticMeshComponent->SetCollisionProfileName("NoCollision");
	StaticMeshComponent->SetReceivesDecals(false);
	
	ProjectileMovementComponent->InitialSpeed = 3000.f;
	ProjectileMovementComponent->MaxSpeed = 3000.f;
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
	
	SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &AMA_ProjectileBase::OnOverlapBegin);
	SphereComponent->OnComponentHit.AddDynamic(this, &AMA_ProjectileBase::OnHit);
	
	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>("NiagaraComponent");
	NiagaraComponent->SetupAttachment(SphereComponent);
	NiagaraComponent->SetAutoActivate(false);

	LoopSFXComponent = CreateDefaultSubobject<UAudioComponent>("LoopSFXComponent");
	LoopSFXComponent->SetupAttachment(SphereComponent);
	LoopSFXComponent->SetAutoActivate(false);
	
	InitialLifeSpan = 10.f;
}

void AMA_ProjectileBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SphereComponent->SetSphereRadius(BaseCollisionRadius);
}

// Called when the game starts or when spawned
void AMA_ProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	// InitializeProjectile 호출 전 오버랩이 발생하지 않도록 콜리전을 끈다.
	// InitializeProjectile 마지막에 다시 켜면 그 시점에 오버랩 중인 액터들도
	// BeginOverlap 이벤트를 정상적으로 받는다.
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (DisableTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			DisableTimerHandle,
			this,
			&AMA_ProjectileBase::TryDestroy,
			DisableTime,
			false
		);
	}
}

void AMA_ProjectileBase::AddIgnoredActor(AActor* Actor)
{
	if (Actor)
	{
		IgnoredActors.AddUnique(Actor);
	}
}

bool AMA_ProjectileBase::IsActorIgnored(AActor* Actor) const
{
	return Actor && IgnoredActors.Contains(Actor);
}

void AMA_ProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bDestroyPending) return;
	if (!bHasProjectileTickEffects) return;

	ApplyTickEffects(DeltaTime);
}

void AMA_ProjectileBase::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
}

void AMA_ProjectileBase::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	const FVector HitLocation = Hit.ImpactPoint.IsNearlyZero() ? GetActorLocation() : FVector(Hit.ImpactPoint);
	PlayHitSFXAtLocation(HitLocation);

	if (ShouldApplyProjectileEffects())
	{
		SpawnHitVFXAtLocation(HitLocation);
	}
}

bool AMA_ProjectileBase::IsEnemyProjectile() const
{
	return CollisionProfileName == FName(TEXT("EnemyProjectile"));
}

EMADamageTargetPolicy AMA_ProjectileBase::GetDamageTargetPolicy() const
{
	return MADamageTargetPolicy::FromProjectileCollisionProfile(CollisionProfileName);
}

bool AMA_ProjectileBase::CanApplyDirectDamageTo(AActor* Target) const
{
	return MADamageTargetPolicy::CanDamageTarget(Target, GetDamageTargetPolicy());
}

bool AMA_ProjectileBase::ShouldApplyProjectileEffects() const
{
	return !IsEnemyProjectile();
}

TSubclassOf<UDamageType> AMA_ProjectileBase::ResolveDamageTypeClass(TSubclassOf<UDamageType> InDamageTypeClass) const
{
	if (InDamageTypeClass)
	{
		return InDamageTypeClass;
	}

	return DamageTypeClass ? DamageTypeClass : TSubclassOf<UDamageType>(UDamageType::StaticClass());
}

float AMA_ProjectileBase::ComputeDamageWithDamageTypeScale(float DamageAmount, TSubclassOf<UDamageType> InDamageTypeClass) const
{
	const TSubclassOf<UDamageType> ResolvedDamageType = ResolveDamageTypeClass(InDamageTypeClass);
	const AMA_CharacterBase* PlayerCharacter = Cast<AMA_CharacterBase>(GetInstigator());
	const AMA_PlayerStateBase* MAPlayerState = PlayerCharacter ? PlayerCharacter->GetMAPlayerState() : nullptr;
	return MAPlayerState ? MAPlayerState->ApplyDamageTypeScale(DamageAmount, ResolvedDamageType) : DamageAmount;
}

int32 AMA_ProjectileBase::ApplyRadialDamageByTargetPolicy(
	const FVector& Origin,
	float Radius,
	float DamageAmount,
	const TArray<AActor*>& InIgnoredActors,
	TSubclassOf<UDamageType> InDamageTypeClass
)
{
	UWorld* World = GetWorld();
	if (!World || Radius <= 0.f || DamageAmount <= 0.f)
	{
		return 0;
	}

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActors(InIgnoredActors);
	for (const TObjectPtr<AActor>& Actor : IgnoredActors)
	{
		if (Actor)
		{
			QueryParams.AddIgnoredActor(Actor.Get());
		}
	}

	TArray<FOverlapResult> OverlapResults;
	const bool bFoundTargets = World->OverlapMultiByObjectType(
		OverlapResults,
		Origin,
		FQuat::Identity,
		MABuildDamageObjectQueryParams(GetDamageTargetPolicy()),
		FCollisionShape::MakeSphere(Radius),
		QueryParams
	);

	if (!bFoundTargets)
	{
		return 0;
	}

	const TSubclassOf<UDamageType> ResolvedDamageType = ResolveDamageTypeClass(InDamageTypeClass);
	const float ScaledDamageAmount = ComputeDamageWithDamageTypeScale(DamageAmount, ResolvedDamageType);

	FRadialDamageEvent RadialDamageEvent;
	RadialDamageEvent.DamageTypeClass = ResolvedDamageType;
	RadialDamageEvent.Origin = Origin;
	RadialDamageEvent.Params = FRadialDamageParams(ScaledDamageAmount, 0.f, 0.f, Radius, 1.f);

	TSet<AActor*> DamagedActors;
	int32 AppliedCount = 0;
	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* TargetActor = Result.GetActor();
		if (!TargetActor || DamagedActors.Contains(TargetActor))
		{
			continue;
		}

		if (!CanApplyDirectDamageTo(TargetActor))
		{
			continue;
		}

		DamagedActors.Add(TargetActor);
		const float AppliedDamage = TargetActor->TakeDamage(
			ScaledDamageAmount,
			RadialDamageEvent,
			GetInstigatorController(),
			this
		);

		if (AppliedDamage > 0.f)
		{
			++AppliedCount;
		}
	}

	return AppliedCount;
}

void AMA_ProjectileBase::TryDestroy()
{
	if (bDestroyPending) return;
	bDestroyPending = true;
	bHasProjectileTickEffects = false;
	SetActorTickEnabled(false);

	GetWorldTimerManager().ClearTimer(DisableTimerHandle);
	GetWorldTimerManager().ClearTimer(RangeDestroyTimerHandle);

	// 충돌·이동 즉시 중단 — 파티클이 사라지는 동안 게임 로직에서 분리
	SetActorEnableCollision(false);
	StaticMeshComponent->SetVisibility(false, true);
	ProjectileMovementComponent->StopMovementImmediately();
	ProjectileMovementComponent->SetComponentTickEnabled(false);

	StopLoopSFX();
	PlayDestroySFX(GetActorLocation());

	// 부착된 NiagaraComponent를 Deactivate해 파티클이 자연스럽게 소멸하도록 둠
	NiagaraComponent->Deactivate();

	ApplyDestroyEffects(GetActorLocation());

	if (DestroyEffects.Num() > 0)
	{
		int32 Index = FMath::RandRange(0, DestroyEffects.Num() - 1);

		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			GetWorld(),
			DestroyEffects[Index],
			GetActorLocation(),
			GetActorRotation(),
			GetDestroyEffectScale()
		);
	}
	// else
	// {
	// 	UE_LOG(LogTemp, Warning, TEXT("Player Projectile Don't Exist DestroyEffect. Actor : %s"), *this->GetName());
	// }

	// 파티클 수명만큼 기다린 후 Actor 소멸
	SetLifeSpan(NiagaraFadeDelay);
}

void AMA_ProjectileBase::StartRangeDestroyTimer(float Range, float Speed)
{
	GetWorldTimerManager().ClearTimer(RangeDestroyTimerHandle);

	if (Range <= 0.f || Speed <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float LifeTime = Range / Speed;
	if (!FMath::IsFinite(LifeTime) || LifeTime <= 0.f)
	{
		return;
	}

	GetWorldTimerManager().SetTimer(
		RangeDestroyTimerHandle,
		this,
		&AMA_ProjectileBase::TryDestroy,
		LifeTime,
		false
	);
}

void AMA_ProjectileBase::InitializeProjectile(const FMAProjectileInitParams& InitParams)
{
	CollisionProfileName = InitParams.CollisionProfileName;
	Effects = InitParams.Effects;
	bHasProjectileTickEffects = HasProjectileTickEffects();
	SetActorTickEnabled(bHasProjectileTickEffects);
	BaseEffectContext = InitParams.EffectContext;
	SourceType = InitParams.SourceType;
	Damage = InitParams.Damage;
	Pierce = InitParams.Pierce;
	MaxRange = InitParams.Range;
	SourceProjectileSpeed = InitParams.ProjectileSpeed;
	DamageTypeClass = InitParams.DamageTypeClass;
	CurrentScale = FVector(InitParams.Scale);

	SphereComponent->SetSphereRadius(BaseCollisionRadius * InitParams.Scale);
	const bool bHasScaleParam = HasProjectileNiagaraScaleParameter(NiagaraComponent ? NiagaraComponent->GetAsset() : nullptr);
	
	if (bHasScaleParam)
	{
		NiagaraComponent->SetVariableFloat(ProjectileNiagaraScaleParameterName, InitParams.Scale * ProjectileNiagaraScaleBaseMultiplier);
	}
	else
	{
		UE_LOG(LogTemp, Verbose, TEXT("[%s] Niagara 'Scale' parameter not found. Falling back to Actor Scale."), *GetName());
		SetActorScale3D(CurrentScale);
	}

	if (SpawnEffect)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			GetWorld(),
			SpawnEffect,
			GetActorLocation(),
			GetActorRotation(),
			GetSpawnEffectScale()
		);
	}

	PlaySpawnSFX();
	StartLoopSFX();
}

FVector AMA_ProjectileBase::GetSpawnEffectScale() const
{
	return CurrentScale;
}

FVector AMA_ProjectileBase::GetDestroyEffectScale() const
{
	return CurrentScale;
}

FVector AMA_ProjectileBase::GetHitEffectScale() const
{
	return CurrentScale;
}

FMAProjectileEventInfo AMA_ProjectileBase::MakeProjectileEventInfo() const
{
	FMAProjectileEventInfo Info;
	Info.Damage          = Damage;
	Info.Pierce          = Pierce;
	Info.Range           = MaxRange;
	Info.Scale           = CurrentScale.X;
	Info.ProjectileSpeed = SourceProjectileSpeed > 0.f ? SourceProjectileSpeed : ProjectileMovementComponent->MaxSpeed;

	return Info;
}

void AMA_ProjectileBase::DispatchHitEffects(AActor* HitActor, FVector EffectLocation, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	MAEffectCascade::DispatchHitEffects(
		Effects,
		HitActor,
		EffectLocation,
		Info,
		Context,
		FMAEffectCascadeSource::FromProjectile(this)
	);
}

void AMA_ProjectileBase::ApplyEffects(AActor* HitActor, FVector EffectLocation)
{
	PlayHitSFXAtLocation(EffectLocation);

	if (!ShouldApplyProjectileEffects())
	{
		return;
	}

	const FMAProjectileEventInfo Info = MakeProjectileEventInfo();
	const FMAEffectCascadeContext HitContext = BaseEffectContext;
	DispatchHitEffects(HitActor, EffectLocation, Info, HitContext);

	SpawnHitVFXAtLocation(EffectLocation);
}

void AMA_ProjectileBase::SpawnHitVFXAtLocation(FVector HitLocation)
{
	if (HitEffects.Num() > 0)
	{
		int32 Index = FMath::RandRange(0, HitEffects.Num() - 1);
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			GetWorld(),
			HitEffects[Index],
			HitLocation,
			GetActorRotation(),
			GetHitEffectScale()
		);
	}
}

void AMA_ProjectileBase::DispatchDestroyEffects(FVector DestroyLocation, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	for (UMA_ProjectileEffect* Effect : Effects)
	{
		if (!Effect)
		{
			continue;
		}

		const FMAEffectCascadeSource Source = FMAEffectCascadeSource::FromProjectile(this);
		if (!Effect->CanTriggerFromContext(Context, Source))
		{
			continue;
		}

		UClass* EffectClass = Effect->GetClass();
		if (Context.HasTriggered(EffectClass))
		{
			continue;
		}

		FMAEffectCascadeContext EffectContext = Context;
		EffectContext.bTriggeredByAnotherEffect = Context.bTriggeredByAnotherEffect || !Context.TriggeredEffectClasses.IsEmpty();
		EffectContext.AddTriggered(EffectClass);
		Effect->OnProjectileDestroyWithContext(this, DestroyLocation, Info, EffectContext);
	}
}

void AMA_ProjectileBase::ApplyDestroyEffects(FVector DestroyLocation)
{
	if (!ShouldApplyProjectileEffects())
	{
		return;
	}

	const FMAProjectileEventInfo Info = MakeProjectileEventInfo();
	DispatchDestroyEffects(DestroyLocation, Info, BaseEffectContext);
}

void AMA_ProjectileBase::ApplyTickEffects(float DeltaTime)
{
	if (!ShouldApplyProjectileEffects())
	{
		return;
	}

	const FMAProjectileEventInfo Info = MakeProjectileEventInfo();

	for (UMA_ProjectileEffect* Effect : Effects)
	{
		if (Effect)
		{
			Effect->OnProjectileTick(this, Info, DeltaTime);
		}
	}
}

bool AMA_ProjectileBase::HasProjectileTickEffects() const
{
	if (!ShouldApplyProjectileEffects())
	{
		return false;
	}

	for (const UMA_ProjectileEffect* Effect : Effects)
	{
		if (Effect && Effect->NeedsProjectileTick())
		{
			return true;
		}
	}

	return false;
}

void AMA_ProjectileBase::PlayRandomSFXAtLocation(const TArray<TObjectPtr<USoundBase>>& Sounds, FVector Location) const
{
	TArray<USoundBase*> ValidSounds;
	ValidSounds.Reserve(Sounds.Num());

	for (const TObjectPtr<USoundBase>& Sound : Sounds)
	{
		if (Sound)
		{
			ValidSounds.Add(Sound.Get());
		}
	}

	if (ValidSounds.IsEmpty())
	{
		return;
	}

	USoundBase* Sound = ValidSounds[FMath::RandHelper(ValidSounds.Num())];
	UGameplayStatics::PlaySoundAtLocation(this, Sound, Location);
}

void AMA_ProjectileBase::PlaySpawnSFX()
{
	PlayRandomSFXAtLocation(SFXSet.Spawn, GetActorLocation());
}

void AMA_ProjectileBase::PlayHitSFXAtLocation(FVector HitLocation)
{
	PlayRandomSFXAtLocation(SFXSet.Hit, HitLocation);
}

void AMA_ProjectileBase::PlayDestroySFX(FVector DestroyLocation)
{
	PlayRandomSFXAtLocation(SFXSet.Destroy, DestroyLocation);
}

void AMA_ProjectileBase::StartLoopSFX()
{
	if (!LoopSFXComponent || !SFXSet.Loop)
	{
		return;
	}

	LoopSFXComponent->SetSound(SFXSet.Loop.Get());
	LoopSFXComponent->Play();
}

void AMA_ProjectileBase::StopLoopSFX()
{
	if (LoopSFXComponent && LoopSFXComponent->IsPlaying())
	{
		LoopSFXComponent->Stop();
	}
}

void AMA_ProjectileBase::HandleRoomTransitionCleanup_Implementation()
{
	TryDestroy();
}

void AMA_ProjectileBase::HandleRoomClearCleanup_Implementation()
{
	TryDestroy();
}
