#include "Contents/MA_ExplosiveDamageableActor.h"

#include "AI/MA_TelegraphActor.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Utility/MA_CollisionChannels.h"

namespace
{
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

AMA_ExplosiveDamageableActor::AMA_ExplosiveDamageableActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMA_ExplosiveDamageableActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bFuseStarted && !bExploded && IsValid(ActiveTelegraph))
	{
		UpdateExplosionTelegraphTransform();
		SetActorTickEnabled(true);
	}
}

void AMA_ExplosiveDamageableActor::HandleHealthDepleted(AController* EventInstigator, AActor* DamageCauser)
{
	StartFuse(EventInstigator, DamageCauser);
}

void AMA_ExplosiveDamageableActor::HandleRoomTransitionCleanup_Implementation()
{
	GetWorldTimerManager().ClearTimer(FuseTimerHandle);
	DestroyExplosionTelegraph();
	StopWarningEffect(true);

	Super::HandleRoomTransitionCleanup_Implementation();
}

void AMA_ExplosiveDamageableActor::HandleRoomClearCleanup_Implementation()
{
	GetWorldTimerManager().ClearTimer(FuseTimerHandle);
	DestroyExplosionTelegraph();
	StopWarningEffect(true);

	Super::HandleRoomClearCleanup_Implementation();
}

void AMA_ExplosiveDamageableActor::StartFuse(AController* EventInstigator, AActor* DamageCauser)
{
	if (bFuseStarted || bExploded)
	{
		return;
	}

	bFuseStarted = true;
	FuseInstigatorController = EventInstigator;
	FuseDamageCauser = DamageCauser;

	if (FuseDuration > 0.f)
	{
		StartWarningEffect(FuseDuration);
		if (AMA_TelegraphActor* Telegraph = SpawnExplosionTelegraph())
		{
			Telegraph->StartFillProgress(FuseDuration);
		}
		SetActorTickEnabled(true);
		GetWorldTimerManager().SetTimer(FuseTimerHandle, this, &AMA_ExplosiveDamageableActor::Explode, FuseDuration, false);
		return;
	}

	Explode();
}

void AMA_ExplosiveDamageableActor::Explode()
{
	if (bExploded)
	{
		return;
	}

	bExploded = true;
	GetWorldTimerManager().ClearTimer(FuseTimerHandle);

	StopWarningEffect(false);
	DestroyExplosionTelegraph();

	ApplyExplosionDamage();
	PlayExplosionVFX();
	PlayExplosionSFX();
	PlayExplosionCameraShake();

	if (bDestroyAfterExplosion)
	{
		BreakApart(
			FuseInstigatorController.Get(),
			FuseDamageCauser.Get(),
			MakeRadialFractureImpulseParams(GetActorLocation(), FuseInstigatorController.Get(), FuseDamageCauser.Get())
		);
	}
}

AMA_TelegraphActor* AMA_ExplosiveDamageableActor::SpawnExplosionTelegraph()
{
	if (!TelegraphActorClass)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (IsValid(ActiveTelegraph))
	{
		return ActiveTelegraph;
	}

	const FTransform WorldTransform = TelegraphOffsetTransform * GetActorTransform();
	FRotator SpawnRotation = WorldTransform.GetRotation().Rotator();
	SpawnRotation.Pitch -= 90.f;
	SpawnRotation.Roll = 0.f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ActiveTelegraph = World->SpawnActor<AMA_TelegraphActor>(
		TelegraphActorClass,
		WorldTransform.GetLocation(),
		SpawnRotation,
		SpawnParams
	);

	if (IsValid(ActiveTelegraph))
	{
		ActiveTelegraph->InitializeTelegraph(TelegraphMaterial, TelegraphHalfExtent, 0.f);
		UpdateExplosionTelegraphTransform();
	}

	return ActiveTelegraph;
}

void AMA_ExplosiveDamageableActor::UpdateExplosionTelegraphTransform()
{
	if (!IsValid(ActiveTelegraph))
	{
		return;
	}

	const FVector LocalOffset = TelegraphOffsetTransform.GetLocation();
	FVector TelegraphLocation = GetActorLocation() + FVector(LocalOffset.X, LocalOffset.Y, 0.f);

	UWorld* World = GetWorld();
	if (World && TelegraphGroundTraceDistance > 0.f)
	{
		const FVector TraceStart = FVector(TelegraphLocation.X, TelegraphLocation.Y, GetActorLocation().Z + TelegraphGroundTraceDistance * 0.5f);
		const FVector TraceEnd = FVector(TelegraphLocation.X, TelegraphLocation.Y, GetActorLocation().Z - TelegraphGroundTraceDistance);

		FHitResult Hit;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);
		QueryParams.AddIgnoredActor(ActiveTelegraph);

		if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
		{
			TelegraphLocation.Z = Hit.ImpactPoint.Z + TelegraphGroundOffset;
		}
		else
		{
			TelegraphLocation.Z = GetActorLocation().Z - TelegraphFallbackBelowActor;
		}
	}

	const FRotator TelegraphRotation(-90.f, 0.f, 0.f);

	ActiveTelegraph->UpdateTelegraph(TelegraphLocation, TelegraphRotation, TelegraphHalfExtent);
}

void AMA_ExplosiveDamageableActor::DestroyExplosionTelegraph()
{
	if (IsValid(ActiveTelegraph))
	{
		ActiveTelegraph->DestroyTelegraph();
		ActiveTelegraph = nullptr;
	}
}

void AMA_ExplosiveDamageableActor::ApplyExplosionDamage()
{
	UWorld* World = GetWorld();
	if (!World || ExplosionRadius <= 0.f || ExplosionDamage <= 0.f)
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
		FCollisionShape::MakeSphere(ExplosionRadius),
		QueryParams
	);

	if (bDrawDebugDamage)
	{
		DrawDebugSphere(World, GetActorLocation(), ExplosionRadius, 16, bHit ? FColor::Red : FColor::Green, false, DebugDrawTime, 0, 2.f);
	}

	if (bHit)
	{
		ApplyDamageToUniqueTargets(OverlapResults);
	}
}

void AMA_ExplosiveDamageableActor::PlayExplosionVFX()
{
	if (!ExplosionVFX)
	{
		return;
	}

	const bool bHasScaleParameter = NiagaraSystemHasFloatParameter(ExplosionVFX, FName("Scale"));
	UNiagaraComponent* ExplosionVFXComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		ExplosionVFX,
		GetActorLocation(),
		FRotator::ZeroRotator,
		bHasScaleParameter ? FVector::OneVector : ExplosionVFXScale,
		true,
		false,
		ENCPoolMethod::AutoRelease
	);

	if (ExplosionVFXComp)
	{
		if (bHasScaleParameter)
		{
			ExplosionVFXComp->SetVariableFloat(FName("Scale"), GetNiagaraFloatScale(ExplosionVFXScale));
		}
		ExplosionVFXComp->Activate(true);
	}
}

void AMA_ExplosiveDamageableActor::PlayExplosionSFX()
{
	if (ExplosionSFX)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSFX, GetActorLocation());
	}
}

void AMA_ExplosiveDamageableActor::PlayExplosionCameraShake()
{
	if (!CameraShakeClass)
	{
		return;
	}

	UGameplayStatics::PlayWorldCameraShake(
		GetWorld(),
		CameraShakeClass,
		GetActorLocation(),
		ShakeInnerRadius,
		ShakeOuterRadius,
		1.f,
		false
	);
}

void AMA_ExplosiveDamageableActor::ApplyDamageToUniqueTargets(const TArray<FOverlapResult>& OverlapResults)
{
	TSet<AActor*> UniqueTargets;

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* ResultActor = Result.GetActor();
		if (IsValid(ResultActor) && ResultActor != this)
		{
			UniqueTargets.Add(ResultActor);
		}
	}

	AController* InstigatorController = FuseInstigatorController.Get();

	FRadialDamageEvent RadialDamageEvent;
	RadialDamageEvent.DamageTypeClass = DamageTypeClass ? DamageTypeClass : TSubclassOf<UDamageType>(UDamageType::StaticClass());
	RadialDamageEvent.Origin = GetActorLocation();
	RadialDamageEvent.Params = FRadialDamageParams(ExplosionDamage, 0.f, 0.f, ExplosionRadius, 1.f);

	for (AActor* Target : UniqueTargets)
	{
		Target->TakeDamage(ExplosionDamage, RadialDamageEvent, InstigatorController, this);
	}
}
