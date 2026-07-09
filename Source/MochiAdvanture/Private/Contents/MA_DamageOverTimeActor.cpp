#include "Contents/MA_DamageOverTimeActor.h"

#include "Components/SphereComponent.h"
#include "Contents/MA_NavArea_Hazard.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NavModifierComponent.h"
#include "NiagaraComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "TimerManager.h"

AMA_DamageOverTimeActor::AMA_DamageOverTimeActor()
{
	PrimaryActorTick.bCanEverTick = false;

	DamageSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DamageSphere"));
	SetRootComponent(DamageSphere);
	DamageSphere->SetSphereRadius(DamageRadius);
	DamageSphere->SetCollisionProfileName(TEXT("Trigger"));

	NavModifier = CreateDefaultSubobject<UNavModifierComponent>(TEXT("NavModifier"));
	HazardAreaClass = UMA_NavArea_Hazard::StaticClass();
	NavModifier->SetAreaClass(HazardAreaClass);

	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	NiagaraComponent->SetupAttachment(DamageSphere);
	NiagaraComponent->SetAutoActivate(true);
}

void AMA_DamageOverTimeActor::InitializeDamageOverTime(
	float InDamage,
	float InDamageInterval,
	float InDamageRadius,
	float InDuration,
	TSubclassOf<UDamageType> InDamageTypeClass,
	EMADamageTargetPolicy InTargetPolicy)
{
	Damage = FMath::Max(0.f, InDamage);
	DamageInterval = FMath::Max(0.05f, InDamageInterval);
	DamageRadius = FMath::Max(0.f, InDamageRadius);
	DamageTypeClass = InDamageTypeClass;
	TargetPolicy = InTargetPolicy;

	RefreshDamageSphere();
	if (HasActorBegunPlay())
	{
		ProcessOverlappingTargets();
	}

	GetWorldTimerManager().ClearTimer(ExpireTimerHandle);
	if (InDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			ExpireTimerHandle,
			this,
			&AMA_DamageOverTimeActor::ExpireDamageOverTime,
			InDuration,
			false
		);
	}
}

void AMA_DamageOverTimeActor::AddIgnoredActor(AActor* Actor)
{
	if (Actor)
	{
		IgnoredActors.AddUnique(Actor);
	}
}

void AMA_DamageOverTimeActor::HandleRoomTransitionCleanup_Implementation()
{
	Destroy();
}

void AMA_DamageOverTimeActor::HandleRoomClearCleanup_Implementation()
{
	Destroy();
}

void AMA_DamageOverTimeActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshDamageSphere();
	if (HazardAreaClass)
	{
		NavModifier->SetAreaClass(HazardAreaClass);
	}
}

void AMA_DamageOverTimeActor::BeginPlay()
{
	Super::BeginPlay();

	RefreshDamageSphere();
	DamageSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_DamageOverTimeActor::OnDamageSphereBeginOverlap);
	DamageSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_DamageOverTimeActor::OnDamageSphereEndOverlap);
	ProcessOverlappingTargets();
}

void AMA_DamageOverTimeActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ExpireTimerHandle);
	ClearDamageTimers();

	Super::EndPlay(EndPlayReason);
}

void AMA_DamageOverTimeActor::OnDamageSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	if (!CanDamageTarget(OtherActor) || IsActorIgnored(OtherActor))
	{
		return;
	}

	StartDamaging(OtherActor);
}

void AMA_DamageOverTimeActor::OnDamageSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!CanDamageTarget(OtherActor))
	{
		return;
	}

	StopDamaging(OtherActor);
}

void AMA_DamageOverTimeActor::RefreshDamageSphere()
{
	if (DamageSphere)
	{
		DamageSphere->SetSphereRadius(DamageRadius, true);
		ApplyDamageSphereCollisionPolicy();
	}
}

void AMA_DamageOverTimeActor::ApplyDamageSphereCollisionPolicy()
{
	MADamageTargetPolicy::ApplyCollisionResponses(DamageSphere, TargetPolicy);
}

void AMA_DamageOverTimeActor::ProcessOverlappingTargets()
{
	if (!DamageSphere)
	{
		return;
	}

	const bool bGenerateOverlapEvents = DamageSphere->GetGenerateOverlapEvents();
	DamageSphere->SetGenerateOverlapEvents(false);
	DamageSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	DamageSphere->GetOverlappingActors(OverlappingActors);
	DamageSphere->SetGenerateOverlapEvents(bGenerateOverlapEvents);

	for (AActor* Actor : OverlappingActors)
	{
		if (!CanDamageTarget(Actor) || IsActorIgnored(Actor))
		{
			continue;
		}

		StartDamaging(Actor);
	}
}

void AMA_DamageOverTimeActor::ExpireDamageOverTime()
{
	GetWorldTimerManager().ClearTimer(ExpireTimerHandle);
	ClearDamageTimers();

	if (DamageSphere)
	{
		DamageSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (NiagaraComponent)
	{
		NiagaraComponent->Deactivate();
	}

	OnDamageOverTimeExpired();
	SetLifeSpan(ExpireDestroyDelay);
}

void AMA_DamageOverTimeActor::ClearDamageTimers()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		for (TPair<TWeakObjectPtr<AActor>, FTimerHandle>& Entry : DamageTimers)
		{
			TimerManager.ClearTimer(Entry.Value);
		}
	}
	DamageTimers.Empty();
	OverlapCounts.Empty();
}

bool AMA_DamageOverTimeActor::IsActorIgnored(AActor* Actor) const
{
	return Actor && IgnoredActors.Contains(Actor);
}

bool AMA_DamageOverTimeActor::CanDamageTarget(AActor* Actor) const
{
	return MADamageTargetPolicy::CanDamageTarget(Actor, TargetPolicy);
}

void AMA_DamageOverTimeActor::StartDamaging(AActor* Target)
{
	if (!Target) return;

	if (int32* OverlapCount = OverlapCounts.Find(Target))
	{
		++(*OverlapCount);
		return;
	}

	OverlapCounts.Add(Target, 1);
	if (DamageTimers.Contains(Target)) return;

	ApplyDamageOverTime(Target);

	FTimerHandle TimerHandle;
	TWeakObjectPtr<AActor> WeakTarget = Target;
	GetWorldTimerManager().SetTimer(
		TimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, WeakTarget]()
		{
			AActor* PinnedTarget = WeakTarget.Get();
			if (!PinnedTarget)
			{
				if (FTimerHandle* TimerHandle = DamageTimers.Find(WeakTarget))
				{
					GetWorldTimerManager().ClearTimer(*TimerHandle);
				}
				DamageTimers.Remove(WeakTarget);
				OverlapCounts.Remove(WeakTarget);
				return;
			}
			ApplyDamageOverTime(PinnedTarget);
		}),
		FMath::Max(DamageInterval, 0.05f),
		true
	);

	DamageTimers.Add(Target, TimerHandle);
}

void AMA_DamageOverTimeActor::StopDamaging(AActor* Target)
{
	if (!Target) return;

	int32* OverlapCount = OverlapCounts.Find(Target);
	if (OverlapCount && --(*OverlapCount) > 0)
	{
		return;
	}

	OverlapCounts.Remove(Target);

	FTimerHandle TimerHandle;
	if (DamageTimers.RemoveAndCopyValue(Target, TimerHandle))
	{
		GetWorldTimerManager().ClearTimer(TimerHandle);
	}
}

void AMA_DamageOverTimeActor::ApplyDamageOverTime_Implementation(AActor* Target)
{
	if (!Target || Damage <= 0.f)
	{
		return;
	}

	AController* InstigatorController = GetInstigatorController();
	float DamageToApply = Damage;
	if (const APawn* InstigatorPawn = GetInstigator())
	{
		if (const AMA_PlayerStateBase* PlayerState = InstigatorPawn->GetPlayerState<AMA_PlayerStateBase>())
		{
			DamageToApply = PlayerState->ApplyDamageTypeScale(Damage, DamageTypeClass);
		}
	}

	UGameplayStatics::ApplyDamage(Target, DamageToApply, InstigatorController, this, DamageTypeClass);
}
