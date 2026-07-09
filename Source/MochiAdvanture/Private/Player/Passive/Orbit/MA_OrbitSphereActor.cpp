#include "Player/Passive/Orbit/MA_OrbitSphereActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/Effects/MA_EffectCascade.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/Effects/MA_ProjectileEffect.h"

AMA_OrbitSphereActor::AMA_OrbitSphereActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("SphereCollision"));
	SphereCollision->SetSphereRadius(30.f);
	SphereCollision->SetCollisionProfileName(TEXT("OverlapAll"));
	SphereCollision->SetGenerateOverlapEvents(true);
	SetRootComponent(SphereCollision);

	SphereMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SphereMesh"));
	SphereMesh->SetupAttachment(SphereCollision);
	SphereMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMA_OrbitSphereActor::Initialize(AMA_CharacterBase* InOwnerCharacter, float InDamage, float InHitCooldown, float InSphereScale, bool bInCanTriggerProjectileEffects, TSubclassOf<UDamageType> InDamageTypeClass)
{
	OwnerCharacter   = InOwnerCharacter;
	UpdateStats(InDamage, InHitCooldown, InSphereScale, bInCanTriggerProjectileEffects, InDamageTypeClass);

	SphereCollision->OnComponentBeginOverlap.AddDynamic(this, &AMA_OrbitSphereActor::OnOverlapBegin);
}

void AMA_OrbitSphereActor::SetDamage(float InDamage)
{
	Damage = InDamage;
}

void AMA_OrbitSphereActor::UpdateStats(float InDamage, float InHitCooldown, float InSphereScale, bool bInCanTriggerProjectileEffects, TSubclassOf<UDamageType> InDamageTypeClass)
{
	Damage = InDamage;
	HitCooldown = FMath::Max(InHitCooldown, KINDA_SMALL_NUMBER);
	bCanTriggerProjectileEffects = bInCanTriggerProjectileEffects;
	DamageTypeClass = InDamageTypeClass;

	SetActorScale3D(FVector(FMath::Max(InSphereScale, KINDA_SMALL_NUMBER)));
}

void AMA_OrbitSphereActor::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                           UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                           bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == OwnerCharacter || OtherActor == this)
	{
		return;
	}

	if (!OtherActor->Implements<UMA_DamagableInterface>())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (const float* LastHit = HitCooldownMap.Find(OtherActor))
	{
		if (Now - *LastHit < HitCooldown)
		{
			return;
		}
	}
	HitCooldownMap.Add(OtherActor, Now);

	const FVector ShotDirection = (OtherActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	FHitResult HitResult;
	HitResult.ImpactPoint = GetActorLocation();

	float DamageToApply = Damage;
	if (const AMA_PlayerStateBase* PlayerState = OwnerCharacter ? OwnerCharacter->GetMAPlayerState() : nullptr)
	{
		DamageToApply = PlayerState->ApplyDamageTypeScale(Damage, DamageTypeClass);
	}

	const TSubclassOf<UDamageType> EffectiveDamageType = DamageTypeClass ? DamageTypeClass : TSubclassOf<UDamageType>(UDamageType::StaticClass());
	const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
		OtherActor,
		DamageToApply,
		ShotDirection,
		HitResult,
		OwnerCharacter ? OwnerCharacter->GetController() : nullptr,
		this,
		EffectiveDamageType
	);

	if (AppliedDamage > 0.f && OwnerCharacter && bCanTriggerProjectileEffects)
	{
		if (UMA_CombatComponent* CombatComponent = OwnerCharacter->GetMACombatComponent())
		{
			const TArray<TObjectPtr<UMA_ProjectileEffect>>& ActiveEffects = CombatComponent->GetActiveProjectileEffects();
			if (!ActiveEffects.IsEmpty())
			{
				FMAProjectileEventInfo Info;
				Info.Damage = AppliedDamage;
				Info.Pierce = 0;
				if (const AMA_PlayerStateBase* PlayerState = OwnerCharacter->GetMAPlayerState())
				{
					const FMAPlayerStatSet& FinalStats = PlayerState->GetFinalStats();
					Info.Range = FinalStats.Range;
					Info.Scale = FinalStats.ProjectileScale;
					Info.ProjectileSpeed = FinalStats.ProjectileSpeed;
				}

				FMAEffectCascadeSource Source;
				Source.World = GetWorld();
				Source.Owner = OwnerCharacter;
				Source.Instigator = OwnerCharacter;
				Source.Controller = OwnerCharacter->GetController();
				Source.DamageCauser = this;
				Source.SourceActor = this;
				Source.Effects = &ActiveEffects;
				Source.CollisionProfileName = FName(TEXT("PlayerProjectile"));
				Source.SourceForward = ShotDirection.IsNearlyZero() ? GetActorForwardVector() : ShotDirection;

				MAEffectCascade::DispatchHitEffects(ActiveEffects, OtherActor, OtherActor->GetActorLocation(), Info, FMAEffectCascadeContext(), Source);
			}
		}
	}

	if (HitVFX)
	{
		UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
			GetWorld(),
			HitVFX,
			GetActorLocation(),
			FRotator::ZeroRotator,
			HitVFXScale
		);
	}
}
