// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/MA_AICharacterBase.h"

#include "GameplayTagContainer.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "AI/MA_AIControllerBase.h"
#include "AI/Notify/AnimNotify_AI_HandleBaseAttackNotify.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "AI/MA_TelegraphActor.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameMode/MA_RunGameMode.h"
#include "Interface/MA_DamagableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/Material.h"
#include "UI/MA_EnemyHealthBarWidget.h"
#include "UI/MA_DamageNumberWidget.h"
#include "Contents/MA_SoulPickup.h"
#include "Room/MA_LuckyTreasureChestActor.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Utility/MA_CollisionChannels.h"
#include "Utility/MA_EffectFunctionLibrary.h"
#include "Utility/MA_FootRingComponent.h"


class UBlackboardComponent;

namespace
{
	constexpr int32 EnemyOutlineStencilValue = 2;
	const FName AIVFXScaleParameterName(TEXT("Scale"));
	const FName AIVFXSizeParameterName(TEXT("_Size"));
	TMap<UNiagaraSystem*, FName> AIVFXScaleParameterNameCache;

	bool HasAIVFXFloatParameter(UNiagaraSystem* System, const TCHAR* ParameterName)
	{
		if (!System)
		{
			return false;
		}

		TArray<FNiagaraVariable> ExposedParams;
		System->GetExposedParameters().GetParameters(ExposedParams);
		return ExposedParams.ContainsByPredicate([ParameterName](const FNiagaraVariable& Var)
		{
			const FString Name = Var.GetName().ToString();
			return Name == FString::Printf(TEXT("User.%s"), ParameterName) || Name == ParameterName;
		});
	}

	FName ResolveAIVFXScaleParameterName(UNiagaraSystem* System)
	{
		if (!System)
		{
			return NAME_None;
		}

		if (const FName* CachedName = AIVFXScaleParameterNameCache.Find(System))
		{
			return *CachedName;
		}

		FName ResolvedName = NAME_None;
		if (HasAIVFXFloatParameter(System, TEXT("Scale")))
		{
			ResolvedName = AIVFXScaleParameterName;
		}
		else if (HasAIVFXFloatParameter(System, TEXT("_Size")))
		{
			ResolvedName = AIVFXSizeParameterName;
		}

		AIVFXScaleParameterNameCache.Add(System, ResolvedName);
		return ResolvedName;
	}

	float GetAIVFXScaleScalar(const FVector& Scale)
	{
		return FMath::Max(Scale.X, FMath::Max(Scale.Y, Scale.Z));
	}
}

AMA_AICharacterBase::AMA_AICharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->bUseRVOAvoidance = true;
	TagToBlackboardKey.Add(FGameplayTag::RequestGameplayTag(TEXT("State.CC.Frozen")), TEXT("Frozen"));
	TagToBlackboardKey.Add(FGameplayTag::RequestGameplayTag(TEXT("State.CC.Stun")), TEXT("Stun"));
	
	GetCapsuleComponent()->SetCollisionProfileName("EnemyCharacter");
	GetMesh()->SetReceivesDecals(false);
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(EnemyOutlineStencilValue);

	OutlineStencilMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("OutlineStencilMesh"));
	OutlineStencilMesh->SetupAttachment(GetMesh());
	OutlineStencilMesh->bUseAttachParentBound = true;
	OutlineStencilMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OutlineStencilMesh->SetGenerateOverlapEvents(false);
	OutlineStencilMesh->SetReceivesDecals(false);
	OutlineStencilMesh->SetCastShadow(false);
	OutlineStencilMesh->SetRenderInMainPass(false);
	OutlineStencilMesh->SetRenderInDepthPass(false);
	OutlineStencilMesh->SetRenderCustomDepth(false);
	OutlineStencilMesh->SetCustomDepthStencilValue(EnemyOutlineStencilValue);
	OutlineStencilMesh->SetVisibility(false, true);
	OutlineStencilMesh->SetHiddenInGame(false, true);

	FootRingComponent = CreateDefaultSubobject<UMA_FootRingComponent>(TEXT("FootRingComponent"));
	FootRingComponent->SetupAttachment(GetRootComponent());
}

AMA_TelegraphActor* AMA_AICharacterBase::SpawnTelegraphInternal(
	TSubclassOf<AMA_TelegraphActor> InClass,
	UMaterialInterface* InMaterial,
	FVector2D InHalfExtent,
	const FTransform& InWorldTransform,
	FName TelegraphName)
{
	UWorld* World = GetWorld();
	if (!InClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[AICharacter] SpawnTelegraphInternal: TelegraphActorClass가 설정되지 않았습니다 (%s). AnimNotify 또는 Blueprint에서 클래스를 할당하세요."), *GetName());
		return nullptr;
	}
	if (!World)
	{
		return nullptr;
	}

	// 항상 마지막 스폰 데이터를 CapturedTelegraph에 갱신 (하위 호환)
	CapturedTelegraph.WorldLocation = InWorldTransform.GetLocation();
	CapturedTelegraph.WorldRotation = InWorldTransform.GetRotation().Rotator();
	CapturedTelegraph.HalfExtent   = InHalfExtent;

	// 이름이 지정된 경우 맵에도 등록
	if (TelegraphName != NAME_None)
	{
		CapturedTelegraphMap.Add(TelegraphName, CapturedTelegraph);
	}

	FRotator SpawnRotation = InWorldTransform.GetRotation().Rotator();
	SpawnRotation.Pitch -= 90.f;
	SpawnRotation.Roll   = 0.f;

	AMA_TelegraphActor* SpawnedActor = World->SpawnActor<AMA_TelegraphActor>(
		InClass, InWorldTransform.GetLocation(), SpawnRotation
	);

	if (!SpawnedActor)
	{
		return nullptr;
	}

	SpawnedActor->InitializeTelegraph(InMaterial, InHalfExtent, 0.f);
	ActiveTelegraphActors.Add(SpawnedActor);
	return SpawnedActor;
}

AMA_TelegraphActor* AMA_AICharacterBase::SpawnTelegraph(
	TSubclassOf<AMA_TelegraphActor> InClass,
	UMaterialInterface* InMaterial,
	FVector2D InHalfExtent,
	const FTransform& InOffsetTransform,
	FName TelegraphName)
{
	return SpawnTelegraphInternal(InClass, InMaterial, InHalfExtent, InOffsetTransform * GetActorTransform(), TelegraphName);
}

AMA_TelegraphActor* AMA_AICharacterBase::SpawnTelegraphOnTarget(
	TSubclassOf<AMA_TelegraphActor> InClass,
	UMaterialInterface* InMaterial,
	FVector2D InHalfExtent,
	const FTransform& InOffsetTransform,
	FName TelegraphName)
{
	if (!TargetActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AICharacter] SpawnTelegraphOnTarget: TargetActor가 NULL입니다 (%s). 텔레그래프를 스폰할 수 없습니다."), *GetName());
		return nullptr;
	}

	FTransform TargetTransformNoRot(FQuat::Identity, TargetActor->GetActorLocation());
	return SpawnTelegraphInternal(InClass, InMaterial, InHalfExtent, InOffsetTransform * TargetTransformNoRot, TelegraphName);
}

FCapturedTelegraphData AMA_AICharacterBase::GetCapturedTelegraphByName(FName TelegraphName) const
{
	const FCapturedTelegraphData* Found = CapturedTelegraphMap.Find(TelegraphName);
	return Found ? *Found : FCapturedTelegraphData{};
}

void AMA_AICharacterBase::DestroyTelegraph(AMA_TelegraphActor* TelegraphActor)
{
	if (!IsValid(TelegraphActor))
	{
		return;
	}

	ActiveTelegraphActors.Remove(TelegraphActor);
	TelegraphActor->DestroyTelegraph();
}

void AMA_AICharacterBase::ApplyBoxDamageFromCapture(
	const FCapturedTelegraphData& InCaptureData,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	const FRotator ShapeBasisOffset(0.f, -90.f, 0.f);
	const FQuat Rotation = (InCaptureData.WorldRotation + ShapeBasisOffset).Quaternion();
	const FVector HalfExtent3D(InCaptureData.HalfExtent.X, InCaptureData.HalfExtent.Y, 100.f);

	ApplyBoxDamageInternal(InCaptureData.WorldLocation, Rotation, HalfExtent3D, InDamage, InDamageTypeClass, bInDrawDebug, InDebugDrawTime);
}

void AMA_AICharacterBase::ApplyBoxDamage(
	const FVector& InHalfExtent,
	const FTransform& InOffsetTransform,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	const FVector Center = GetActorTransform().TransformPosition(InOffsetTransform.GetLocation());

	const FRotator ActorRotation = GetActorRotation();
	const FRotator OffsetRotation = InOffsetTransform.GetRotation().Rotator();
	const FRotator ShapeBasisOffset(0.f, -90.f, 0.f);
	const FQuat Rotation = (ActorRotation + OffsetRotation + ShapeBasisOffset).Quaternion();

	ApplyBoxDamageInternal(Center, Rotation, InHalfExtent, InDamage, InDamageTypeClass, bInDrawDebug, InDebugDrawTime);
}

void AMA_AICharacterBase::ApplyDamageToUniqueTargets(
	const TArray<FOverlapResult>& OverlapResults,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass)
{
	AController* InstigatorController = GetController();
	TSet<AActor*> UniqueTargets;

	for (const FOverlapResult& Result : OverlapResults)
	{
		AActor* ResultActor = Result.GetActor();
		if (IsValid(ResultActor) && ResultActor != this)
		{
			UniqueTargets.Add(ResultActor);
		}
	}

	for (AActor* ResultActor : UniqueTargets)
	{
		UGameplayStatics::ApplyDamage(ResultActor, InDamage, InstigatorController, this, InDamageTypeClass);
	}
}

void AMA_AICharacterBase::ApplyBoxDamageInternal(
	const FVector& InWorldCenter,
	const FQuat& InWorldRotation,
	const FVector& InHalfExtent,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	TArray<FOverlapResult> OverlapResults;
	const bool bHit = World->OverlapMultiByObjectType(
		OverlapResults, InWorldCenter, InWorldRotation,
		ObjectQueryParams, FCollisionShape::MakeBox(InHalfExtent), QueryParams
	);

	if (bInDrawDebug)
	{
		DrawDebugBox(World, InWorldCenter, InHalfExtent, InWorldRotation,
			bHit ? FColor::Red : FColor::Green, false, InDebugDrawTime, 0, 2.f);
	}

	if (bHit)
	{
		ApplyDamageToUniqueTargets(OverlapResults, InDamage, InDamageTypeClass);
	}
}

void AMA_AICharacterBase::ApplyCircleDamage(
	float InRadius,
	const FTransform& InOffsetTransform,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	const FVector Center = GetActorTransform().TransformPosition(InOffsetTransform.GetLocation());
	ApplyCircleDamageInternal(Center, InRadius, InDamage, InDamageTypeClass, bInDrawDebug, InDebugDrawTime);
}

void AMA_AICharacterBase::ApplyCircleDamageFromCapture(
	const FCapturedTelegraphData& InCaptureData,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	ApplyCircleDamageInternal(InCaptureData.WorldLocation, InCaptureData.HalfExtent.X, InDamage, InDamageTypeClass, bInDrawDebug, InDebugDrawTime);
}

void AMA_AICharacterBase::ApplyCircleDamageInternal(
	const FVector& InWorldCenter,
	float InRadius,
	float InDamage,
	TSubclassOf<UDamageType> InDamageTypeClass,
	bool bInDrawDebug,
	float InDebugDrawTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::PlayerCharacter);
	ObjectQueryParams.AddObjectTypesToQuery(MACollisionChannels::DamageableObject);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	TArray<FOverlapResult> OverlapResults;
	const bool bHit = World->OverlapMultiByObjectType(
		OverlapResults, InWorldCenter, FQuat::Identity,
		ObjectQueryParams, FCollisionShape::MakeSphere(InRadius), QueryParams
	);

	if (bInDrawDebug)
	{
		DrawDebugSphere(World, InWorldCenter, InRadius, 16,
			bHit ? FColor::Red : FColor::Green, false, InDebugDrawTime, 0, 2.f);
	}

	if (bHit)
	{
		ApplyDamageToUniqueTargets(OverlapResults, InDamage, InDamageTypeClass);
	}
}

// Called when the game starts or when spawned
void AMA_AICharacterBase::BeginPlay()
{
	Super::BeginPlay();

	AIStats.Health = AIStats.MaxHealth;

	GetCharacterMovement()->MaxWalkSpeed = AIStats.MoveSpeed;
	GetCharacterMovement()->AvoidanceConsiderationRadius = AIStats.MoveSpeed * 0.5f;

	PlayRandomVFX(SpawnVFX, GetActorLocation(), GetActorRotation(), SpawnVFXScale);

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		OriginalMeshRelativeScale = MeshComp->GetRelativeScale3D();
	}

	TargetActor = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!TargetActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AICharacter] BeginPlay: PlayerPawn을 찾을 수 없습니다 (%s). 플레이어가 아직 스폰되지 않았을 수 있습니다."), *GetName());
	}

	InitializeHitFlashMaterials();
	ConfigureOutlineStencilRendering();
	BindDelegate();

	if (!bIsBoss && EnemyHealthBarWidgetClass)
	{
		CreateEnemyHealthBarWidget();
		ConfigureEnemyHealthBarWidget();
	}

	// if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
	// {
	// 	GM->RegisterEnemy(this);
	// }

}

void AMA_AICharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(HealthBarHideTimerHandle);

	if (EnemyHealthBarWidget)
	{
		EnemyHealthBarWidget->RemoveFromParent();
		EnemyHealthBarWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

bool AMA_AICharacterBase::IsAlive_Implementation() const
{
	return !bIsDead;
}

void AMA_AICharacterBase::ForceKill_Implementation()
{
	Dead();
}

void AMA_AICharacterBase::SetSoulDropRange(int32 InSoulDropMin, int32 InSoulDropMax)
{
	AIStats.SoulDropMin = FMath::Max(0, InSoulDropMin);
	AIStats.SoulDropMax = FMath::Max(AIStats.SoulDropMin, InSoulDropMax);
}

void AMA_AICharacterBase::SetExperienceReward(int32 InExperienceReward)
{
	AIStats.ExperienceReward = FMath::Max(0, InExperienceReward);
}

void AMA_AICharacterBase::SetLuckyChestDropEnabled(bool bEnabled)
{
	bCanDropLuckyChest = bEnabled;
}

void AMA_AICharacterBase::ApplyCurseEnhancement(float HealthMultiplier, float DamageMultiplier, float ScaleMultiplier, float SpeedMultiplier)
{
	if (bCurseEnhanced || bIsDead || bIsBoss)
	{
		return;
	}

	AppliedCurseHealthMultiplier = FMath::Max(0.01f, HealthMultiplier);
	AppliedCurseDamageMultiplier = FMath::Max(0.01f, DamageMultiplier);
	AppliedCurseScaleMultiplier = FMath::Max(0.01f, ScaleMultiplier);
	AppliedCurseSpeedMultiplier = FMath::Max(0.01f, SpeedMultiplier);

	AIStats.MaxHealth *= AppliedCurseHealthMultiplier;
	AIStats.Health = FMath::Max(0.f, AIStats.Health * AppliedCurseHealthMultiplier);
	AIStats.Damage *= AppliedCurseDamageMultiplier;
	AIStats.MoveSpeed *= AppliedCurseSpeedMultiplier;
	SetActorScale3D(GetActorScale3D() * AppliedCurseScaleMultiplier);

	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		MovementComp->MaxWalkSpeed = AIStats.MoveSpeed;
		MovementComp->AvoidanceConsiderationRadius = AIStats.MoveSpeed * 0.5f;
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->GlobalAnimRateScale *= AppliedCurseSpeedMultiplier;
	}

	bCurseEnhanced = true;
	ConfigureEnemyHealthBarWidget();
	SpawnCurseAuraVFX();

	if (bIsBoss)
	{
		OnBossHealthChanged.Broadcast(AIStats.Health, AIStats.MaxHealth);
	}
}

void AMA_AICharacterBase::SpawnCurseAuraVFX()
{
	if (!CurseAuraVFX || CurseAuraComponent)
	{
		return;
	}

	USceneComponent* AttachTarget = GetMesh() ? Cast<USceneComponent>(GetMesh()) : GetRootComponent();
	if (!AttachTarget)
	{
		return;
	}

	const FVector ClampedVFXScale(
		FMath::Max(0.01f, CurseAuraVFXScale.X),
		FMath::Max(0.01f, CurseAuraVFXScale.Y),
		FMath::Max(0.01f, CurseAuraVFXScale.Z)
	);

	CurseAuraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
		CurseAuraVFX,
		AttachTarget,
		NAME_None,
		CurseAuraVFXRelativeLocation,
		FRotator::ZeroRotator,
		ClampedVFXScale,
		EAttachLocation::SnapToTarget,
		true,
		ENCPoolMethod::None,
		true
	);
}

void AMA_AICharacterBase::CreateEnemyHealthBarWidget()
{
	if (EnemyHealthBarWidget || bIsBoss || !EnemyHealthBarWidgetClass)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC)
	{
		return;
	}

	EnemyHealthBarWidget = CreateWidget<UMA_EnemyHealthBarWidget>(PC, EnemyHealthBarWidgetClass);
	if (!EnemyHealthBarWidget)
	{
		return;
	}

	EnemyHealthBarWidget->AddToViewport(3);
	EnemyHealthBarWidget->SetAlignmentInViewport(FVector2D(0.5f, 1.f));
	EnemyHealthBarWidget->SetVisibility(ESlateVisibility::Collapsed);
}

void AMA_AICharacterBase::ConfigureEnemyHealthBarWidget()
{
	if (!GetMesh())
	{
		return;
	}

	const FBoxSphereBounds MeshBounds = GetMesh()->Bounds;

	const float MeshFullWidthX = MeshBounds.BoxExtent.X * 2.f;
	const float MeshFullWidthY = MeshBounds.BoxExtent.Y * 2.f;
	const float MeshAverageXYWidth = (MeshFullWidthX + MeshFullWidthY) * 0.5f;
	const float ReferenceWidth = FMath::Max(EnemyHealthBarReferenceMeshWidth, KINDA_SMALL_NUMBER);
	const float MinScale = FMath::Min(EnemyHealthBarMinScale, EnemyHealthBarMaxScale);
	const float MaxScale = FMath::Max(EnemyHealthBarMinScale, EnemyHealthBarMaxScale);
	const float HealthBarScale = FMath::Clamp(MeshAverageXYWidth / ReferenceWidth, MinScale, MaxScale);

	const FVector2D PositiveBaseDrawSize(
		FMath::Max(EnemyHealthBarBaseDrawSize.X, 1.f),
		FMath::Max(EnemyHealthBarBaseDrawSize.Y, 1.f)
	);
	EnemyHealthBarDrawSize = PositiveBaseDrawSize * HealthBarScale;

	if (EnemyHealthBarWidget)
	{
		EnemyHealthBarWidget->SetDesiredSizeInViewport(EnemyHealthBarDrawSize);
		UpdateEnemyHealthBarScreenPosition();
	}
}

void AMA_AICharacterBase::UpdateEnemyHealthBarScreenPosition()
{
	if (!EnemyHealthBarWidget)
	{
		return;
	}

	const ESlateVisibility CurrentVisibility = EnemyHealthBarWidget->GetVisibility();
	if (CurrentVisibility == ESlateVisibility::Collapsed || CurrentVisibility == ESlateVisibility::Hidden)
	{
		return;
	}

	FVector2D ScreenPosition;
	if (GetEnemyHealthBarScreenPosition(ScreenPosition))
	{
		EnemyHealthBarWidget->SetPositionInViewport(ScreenPosition, true);
	}
}

bool AMA_AICharacterBase::GetEnemyHealthBarScreenPosition(FVector2D& OutScreenPosition) const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC || !GetMesh())
	{
		return false;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PC->GetViewportSize(ViewportSizeX, ViewportSizeY);
	if (ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return false;
	}

	const FBoxSphereBounds MeshBounds = GetMesh()->Bounds;
	const FVector& Origin = MeshBounds.Origin;
	const FVector& Extent = MeshBounds.BoxExtent;

	bool bProjectedAnyCorner = false;
	const float MaxFloat = TNumericLimits<float>::Max();
	FVector2D MinScreen(MaxFloat, MaxFloat);
	FVector2D MaxScreen(-MaxFloat, -MaxFloat);

	for (int32 XSign = -1; XSign <= 1; XSign += 2)
	{
		for (int32 YSign = -1; YSign <= 1; YSign += 2)
		{
			for (int32 ZSign = -1; ZSign <= 1; ZSign += 2)
			{
				const FVector Corner = Origin + FVector(Extent.X * XSign, Extent.Y * YSign, Extent.Z * ZSign);
				FVector2D CornerScreenPosition;
				if (PC->ProjectWorldLocationToScreen(Corner, CornerScreenPosition))
				{
					bProjectedAnyCorner = true;
					MinScreen.X = FMath::Min(MinScreen.X, CornerScreenPosition.X);
					MinScreen.Y = FMath::Min(MinScreen.Y, CornerScreenPosition.Y);
					MaxScreen.X = FMath::Max(MaxScreen.X, CornerScreenPosition.X);
					MaxScreen.Y = FMath::Max(MaxScreen.Y, CornerScreenPosition.Y);
				}
			}
		}
	}

	if (!bProjectedAnyCorner)
	{
		if (!PC->ProjectWorldLocationToScreen(Origin, OutScreenPosition))
		{
			return false;
		}
	}
	else
	{
		OutScreenPosition = FVector2D((MinScreen.X + MaxScreen.X) * 0.5f, MinScreen.Y - EnemyHealthBarScreenPadding);
	}

	const float Margin = FMath::Max(EnemyHealthBarViewportMargin, 0.f);
	const float HalfWidth = FMath::Max(EnemyHealthBarDrawSize.X * 0.5f, 0.f);
	const float Height = FMath::Max(EnemyHealthBarDrawSize.Y, 0.f);
	const float MinX = FMath::Min(Margin + HalfWidth, static_cast<float>(ViewportSizeX));
	const float MaxX = FMath::Max(MinX, static_cast<float>(ViewportSizeX) - Margin - HalfWidth);
	const float MinY = FMath::Min(Margin + Height, static_cast<float>(ViewportSizeY));
	const float MaxY = FMath::Max(MinY, static_cast<float>(ViewportSizeY) - Margin);

	OutScreenPosition.X = FMath::Clamp(OutScreenPosition.X, MinX, MaxX);
	OutScreenPosition.Y = FMath::Clamp(OutScreenPosition.Y, MinY, MaxY);
	return true;
}

void AMA_AICharacterBase::Dead()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	DeathVisualElapsed = 0.f;
	ApplyDeathVisualStaticMaterialParameters();
	ApplyDeathVisualFadeMaterialParameters(0.f);
	RefreshVisualTickEnabled();
	DeactivateCurseAuraVFX();
	GetMesh()->SetRenderCustomDepth(false);
	if (OutlineStencilMesh)
	{
		OutlineStencilMesh->SetRenderCustomDepth(false);
		OutlineStencilMesh->SetVisibility(false, true);
	}

	if (FootRingComponent)
	{
		FootRingComponent->SetRingVisible(false);
	}

	UE_LOG(LogTemp, Verbose, TEXT("[AICharacter] Dead: %s 사망"), *GetName());
	AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode());
	if (!GM)
	{
		UE_LOG(LogTemp, Error, TEXT("[AICharacter] Dead: RunGameMode를 찾을 수 없습니다 (%s). 적 카운트가 갱신되지 않습니다."), *GetName());
	}
	GetWorldTimerManager().ClearTimer(HealthBarHideTimerHandle);
	if (!bIsBoss)
	{
		CreateEnemyHealthBarWidget();
		ConfigureEnemyHealthBarWidget();
		if (EnemyHealthBarWidget)
		{
			EnemyHealthBarWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			UpdateEnemyHealthBarScreenPosition();
			EnemyHealthBarWidget->PlayDeathAnimation();
		}
		else
		{
			EnemyHealthBarWidget = nullptr;
		}
	}
	else
	{
		if (EnemyHealthBarWidget)
		{
			EnemyHealthBarWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (SoulPickupClass)
	{
		const int32 SoulAmount = FMath::RandRange(
			AIStats.SoulDropMin,
			FMath::Max(AIStats.SoulDropMin, AIStats.SoulDropMax)
		);
		if (SoulAmount > 0)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AMA_SoulPickup* Soul = GetWorld()->SpawnActor<AMA_SoulPickup>(
				SoulPickupClass, GetActorLocation(), FRotator::ZeroRotator, SpawnParams))
			{
				Soul->SoulAmount = SoulAmount;
			}
		}
	}

	if (AIStats.ExperienceReward > 0)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
			{
				RunSubsystem->AddExperience(AIStats.ExperienceReward);
			}
		}
	}

	TrySpawnLuckyTreasureChest();

	if (GM)
	{
		GM->NotifyEnemyDied(this);
	}

	OnAIDied.Broadcast(this);

	if (LastDamageInstigatorCharacter)
	{
		LastDamageInstigatorCharacter->OnEnemyKilled.Broadcast();
	}

	StartDeathSequence();
}

void AMA_AICharacterBase::StartDeathSequence_Implementation()
{
	// Death SFX 재생
	PlayRandomSFX(SFXSet.Death);
	PlayRandomVFX(VFXSet.Death, GetActorLocation(), GetActorRotation(), VFXSet.Scale);

	// AI 컨트롤러 해제
	if (AController* Ctrl = GetController())
	{
		Ctrl->UnPossess();
	}

	// 캡슐 충돌 제거
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 재생 중인 몽타주 즉시 중단 (Notify/NotifyState가 래그돌 중 발동되지 않도록)
	if (UAnimInstance* AnimInst = GetMesh()->GetAnimInstance())
	{
		AnimInst->StopAllMontages(0.f);
	}

	// 메시 래그돌 활성화
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetAllBodiesSimulatePhysics(true);
	GetMesh()->SetSimulatePhysics(true);

	// 일정 시간 후 디졸브 시작
	GetWorldTimerManager().SetTimer(
		DeathSequenceTimerHandle,
		this,
		&AMA_AICharacterBase::StartDissolve,
		RagdollToDissolveDelay,
		false
	);
}

void AMA_AICharacterBase::DeactivateCurseAuraVFX()
{
	if (!CurseAuraComponent)
	{
		return;
	}

	CurseAuraComponent->DestroyComponent();
	CurseAuraComponent = nullptr;
}

void AMA_AICharacterBase::StartDissolve()
{
	bIsDissolving = true;
	DissolveElapsed = 0.f;
	RefreshVisualTickEnabled();
}

// Called every frame
void AMA_AICharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateHitAlpha(DeltaTime);
	UpdateHitScalePulse(DeltaTime);
	UpdateEnemyHealthBarScreenPosition();
	UpdateDeathVisual(DeltaTime);
	RefreshVisualTickEnabled();

	if (!bIsDissolving) return;

	DissolveElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(DissolveElapsed / DissolveDuration, 0.f, 1.f);

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (!MID) continue;
		MID->SetScalarParameterValue(TEXT("DissolveAmount"), Alpha);
	}

	if (DissolveElapsed >= DissolveDuration)
	{
		Destroy();
	}
}

void AMA_AICharacterBase::AddAITag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;
	
	AITags.AddTag(InTag);
	SyncBlackboardWithTag(InTag, true);
}

void AMA_AICharacterBase::AddAITags(FGameplayTagContainer& InTags)
{
	AITags.AppendTags(InTags);
	SyncBlackboardWithTagContainer(InTags, true);
}

void AMA_AICharacterBase::RemoveAITag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;
	
	AITags.RemoveTag(InTag);
	SyncBlackboardWithTag(InTag, false);
}

void AMA_AICharacterBase::RemoveAITags(FGameplayTagContainer& InTags)
{
	AITags.RemoveTags(InTags);
	SyncBlackboardWithTagContainer(InTags, false);
}

bool AMA_AICharacterBase::HasAITag(FGameplayTag InTag) const
{
	return AITags.HasTag(InTag);
}

bool AMA_AICharacterBase::HasAllAITags(const FGameplayTagContainer& InTags) const
{
	return AITags.HasAll(InTags);
}

bool AMA_AICharacterBase::HasAnyAITags(const FGameplayTagContainer& InTags) const
{
	return AITags.HasAny(InTags);
}

const FGameplayTagContainer& AMA_AICharacterBase::GetAITags() const
{
	return AITags;
}

void AMA_AICharacterBase::SyncBlackboardWithTag(const FGameplayTag& InTag, bool bHasTag)
{
	const FName* BlackboardKey = TagToBlackboardKey.Find(InTag);
	if (!BlackboardKey)
	{
		return;
	}

	AMA_AIControllerBase* AIController = Cast<AMA_AIControllerBase>(GetController());
	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent();
	if (!BlackboardComponent)
	{
		return;
	}
	BlackboardComponent->SetValueAsBool(*BlackboardKey, bHasTag);
}

void AMA_AICharacterBase::SyncBlackboardWithTagContainer(const FGameplayTagContainer& InTags, bool bHasTag)
{
	for (const FGameplayTag& InTag : InTags)
	{
		SyncBlackboardWithTag(InTag, bHasTag);
	}
}

float AMA_AICharacterBase::PlayAnimMontageByFName(const FName Name, const float PlayRate, const FName StartSectionName)
{
	UAnimMontage* const* FoundMontage = AttackMontages.Find(Name);
	if (!FoundMontage || !IsValid(*FoundMontage))
	{
		UE_LOG(LogTemp, Warning, TEXT("[AICharacter] PlayAnimMontageByFName: 몽타주 '%s'를 AttackMontages에서 찾을 수 없습니다 (%s). Blueprint에서 AttackMontages 맵을 확인하세요."), *Name.ToString(), *GetName());
		return 0.f;
	}

	const float Duration = PlayAnimMontage(*FoundMontage, PlayRate, StartSectionName);
	const float EffectivePlayRate = PlayRate * AppliedCurseSpeedMultiplier;
	return (EffectivePlayRate > 0.f) ? Duration / EffectivePlayRate : 0.f;
}

void AMA_AICharacterBase::HandleAnimNotifyEvent_Implementation(const FName Name, const FAIDamageConstructor& Constructor)
{
	// 기본 구현 없음. Blueprint 서브클래스에서 오버라이드할 것.
}

FVector AMA_AICharacterBase::ResolveFireParams(const FTransform& OffsetTransform) const
{
	const FVector SpawnLocation = GetActorLocation();

	// AI 정면 방향으로 타겟까지 2D 거리만큼 투영 → 기본 착탄 지점
	float Dist = 0.f;
	if (const AActor* Target = GetTargetActor())
	{
		Dist = FVector::Dist2D(SpawnLocation, Target->GetActorLocation());
	}
	const FVector BaseTargetLocation = SpawnLocation + GetActorForwardVector() * Dist;

	// 1단계: Location을 월드 좌표로 직접 더함
	const FVector LocationAdjusted = BaseTargetLocation + OffsetTransform.GetLocation();

	// 2단계: SpawnLocation 기준으로 Rotation 적용
	const FVector ToTarget = OffsetTransform.GetRotation().RotateVector(LocationAdjusted - SpawnLocation);

	return SpawnLocation + ToTarget;
}




void AMA_AICharacterBase::InitializeHitFlashMaterials()
{
	DynamicMaterials.Empty();

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	const int32 MaterialCount = MeshComp->GetNumMaterials();

	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		UMaterialInterface* Material = MeshComp->GetMaterial(Index);
		if (!Material) continue;

		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(Index, Material);
		if (!MID) continue;

		MID->SetVectorParameterValue(TEXT("HitFlashColor"), AIStats.HitFlashColor);
		MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), 0.f);
		DynamicMaterials.Add(MID);
	}

	ApplyPlayerProximityFadeMaterialParameters();
}

void AMA_AICharacterBase::ApplyPlayerProximityFadeMaterialParameters()
{
	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		ApplyPlayerProximityFadeMaterialParameters(MID);
	}
}

void AMA_AICharacterBase::ApplyPlayerProximityFadeMaterialParameters(UMaterialInstanceDynamic* MID)
{
	if (!MID)
	{
		return;
	}

	const float EnabledValue = bEnablePlayerProximityFade ? 1.f : 0.f;
	const float Radius = FMath::Max(0.f, PlayerProximityFadeRadius);
	const float Softness = FMath::Max(1.f, PlayerProximityFadeSoftness);
	const float MinVisibility = FMath::Clamp(PlayerProximityFadeMinVisibility, 0.f, 1.f);

	if (!PlayerProximityFadeEnabledParameterName.IsNone())
	{
		MID->SetScalarParameterValue(PlayerProximityFadeEnabledParameterName, EnabledValue);
	}
	if (!PlayerProximityFadeRadiusParameterName.IsNone())
	{
		MID->SetScalarParameterValue(PlayerProximityFadeRadiusParameterName, Radius);
	}
	if (!PlayerProximityFadeSoftnessParameterName.IsNone())
	{
		MID->SetScalarParameterValue(PlayerProximityFadeSoftnessParameterName, Softness);
	}
	if (!PlayerProximityFadeMinVisibilityParameterName.IsNone())
	{
		MID->SetScalarParameterValue(PlayerProximityFadeMinVisibilityParameterName, MinVisibility);
	}
}

void AMA_AICharacterBase::ConfigureOutlineStencilRendering()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	if (!OutlineStencilMesh || !bEnablePlayerProximityFade)
	{
		MeshComp->SetRenderCustomDepth(true);
		MeshComp->SetCustomDepthStencilValue(EnemyOutlineStencilValue);
		if (OutlineStencilMesh)
		{
			OutlineStencilMesh->SetRenderCustomDepth(false);
			OutlineStencilMesh->SetVisibility(false, true);
		}
		return;
	}

	MeshComp->SetRenderCustomDepth(false);

	OutlineStencilMesh->SetSkeletalMeshAsset(MeshComp->GetSkeletalMeshAsset());
	OutlineStencilMesh->SetLeaderPoseComponent(MeshComp);
	OutlineStencilMesh->SetRelativeTransform(FTransform::Identity);
	OutlineStencilMesh->SetRenderInMainPass(false);
	OutlineStencilMesh->SetRenderInDepthPass(false);
	OutlineStencilMesh->SetRenderCustomDepth(true);
	OutlineStencilMesh->SetCustomDepthStencilValue(EnemyOutlineStencilValue);
	OutlineStencilMesh->SetVisibility(true, true);
	OutlineStencilMesh->SetHiddenInGame(false, true);

	UMaterialInterface* ProxyMaterial = OutlineStencilProxyMaterial ? OutlineStencilProxyMaterial : UMaterial::GetDefaultMaterial(MD_Surface);
	if (ProxyMaterial)
	{
		const int32 MaterialCount = MeshComp->GetNumMaterials();
		for (int32 Index = 0; Index < MaterialCount; ++Index)
		{
			UMaterialInstanceDynamic* ProxyMID = OutlineStencilMesh->CreateDynamicMaterialInstance(Index, ProxyMaterial);
			ApplyPlayerProximityFadeMaterialParameters(ProxyMID);
		}
	}
}

void AMA_AICharacterBase::TriggerHitFlash()
{
	CurrentHitFlashAlpha = AIStats.HitFlashMaxAlpha;

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (!MID) continue;
		MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), CurrentHitFlashAlpha);
	}

	RefreshVisualTickEnabled();
}

void AMA_AICharacterBase::TriggerHitScalePulse(float DamageAmount)
{
	if (!bEnableHitScalePulse || bIsDead)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	const float DamagePulseAlpha = AIStats.MaxHealth > 0.f
		? FMath::Clamp(DamageAmount / (AIStats.MaxHealth * 0.5f), 0.f, 1.f)
		: 0.f;
	const float ScaleIntensity = FMath::Lerp(1.f, HitScalePulseMaxIntensity, DamagePulseAlpha);
	const float DurationScale = FMath::Lerp(1.f, HitScalePulseMaxDurationScale, DamagePulseAlpha);

	const auto BuildScaleMultiplier = [ScaleIntensity](const FVector& BaseScale)
	{
		const FVector Scale = FVector::OneVector + (BaseScale - FVector::OneVector) * ScaleIntensity;
		return FVector(
			FMath::Max(0.01f, Scale.X),
			FMath::Max(0.01f, Scale.Y),
			FMath::Max(0.01f, Scale.Z)
		);
	};

	ActiveHitScalePulseScale = BuildScaleMultiplier(HitScalePulseScale);
	ActiveHitScalePulseGrowDuration = HitScalePulseGrowDuration * DurationScale;
	ActiveHitScalePulseRecoverDuration = HitScalePulseRecoverDuration * DurationScale;

	const float TotalDuration = ActiveHitScalePulseGrowDuration + ActiveHitScalePulseRecoverDuration;
	if (TotalDuration <= 0.f)
	{
		MeshComp->SetRelativeScale3D(OriginalMeshRelativeScale);
		bHitScalePulseActive = false;
		HitScalePulseElapsed = 0.f;
		return;
	}

	HitScalePulseElapsed = 0.f;
	bHitScalePulseActive = true;
	MeshComp->SetRelativeScale3D(OriginalMeshRelativeScale);
	RefreshVisualTickEnabled();
}

void AMA_AICharacterBase::UpdateHitScalePulse(float DeltaTime)
{
	if (!bHitScalePulseActive)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		bHitScalePulseActive = false;
		return;
	}

	HitScalePulseElapsed += DeltaTime;

	const FVector PulseScale = OriginalMeshRelativeScale * ActiveHitScalePulseScale;
	const float TotalDuration = ActiveHitScalePulseGrowDuration + ActiveHitScalePulseRecoverDuration;

	if (TotalDuration <= 0.f || HitScalePulseElapsed >= TotalDuration)
	{
		ResetHitScalePulse();
		return;
	}

	if (ActiveHitScalePulseGrowDuration > 0.f && HitScalePulseElapsed < ActiveHitScalePulseGrowDuration)
	{
		const float Alpha = FMath::Clamp(HitScalePulseElapsed / ActiveHitScalePulseGrowDuration, 0.f, 1.f);
		const float EasedAlpha = FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f);
		MeshComp->SetRelativeScale3D(FMath::Lerp(OriginalMeshRelativeScale, PulseScale, EasedAlpha));
		return;
	}

	const float RecoverElapsed = HitScalePulseElapsed - ActiveHitScalePulseGrowDuration;
	if (ActiveHitScalePulseRecoverDuration > 0.f)
	{
		const float Alpha = FMath::Clamp(RecoverElapsed / ActiveHitScalePulseRecoverDuration, 0.f, 1.f);
		const float EasedAlpha = FMath::InterpEaseOut(0.f, 1.f, Alpha, HitScalePulseRecoverEasePower);
		MeshComp->SetRelativeScale3D(FMath::Lerp(PulseScale, OriginalMeshRelativeScale, EasedAlpha));
	}
	else
	{
		ResetHitScalePulse();
	}
}

void AMA_AICharacterBase::ResetHitScalePulse()
{
	bHitScalePulseActive = false;
	HitScalePulseElapsed = 0.f;
	ActiveHitScalePulseScale = FVector::OneVector;
	ActiveHitScalePulseGrowDuration = 0.f;
	ActiveHitScalePulseRecoverDuration = 0.f;

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetRelativeScale3D(OriginalMeshRelativeScale);
	}

	RefreshVisualTickEnabled();
}

void AMA_AICharacterBase::TrySpawnLuckyTreasureChest()
{
	if (!bCanDropLuckyChest || !LuckyChestClass || LuckyChestDropChance <= 0.f)
	{
		return;
	}

	if (FMath::FRand() > LuckyChestDropChance)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector ActorLocation = GetActorLocation();
	const float CapsuleHalfHeight = GetCapsuleComponent()
		? GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 0.f;
	FVector GroundLocation = ActorLocation - FVector(0.f, 0.f, CapsuleHalfHeight);

	const FVector TraceStart = ActorLocation + FVector(0.f, 0.f, CapsuleHalfHeight + 200.f);
	const FVector TraceEnd = ActorLocation - FVector(0.f, 0.f, FMath::Max(1000.f, CapsuleHalfHeight + 200.f));
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LuckyTreasureChestGroundTrace), false, this);

	FHitResult HitResult;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		GroundLocation = HitResult.ImpactPoint;
	}

	const FVector SpawnLocation = GroundLocation + FVector(0.f, 0.f, LuckyChestSpawnZOffset);
	World->SpawnActor<AMA_LuckyTreasureChestActor>(
		LuckyChestClass,
		SpawnLocation,
		GetActorRotation(),
		SpawnParams
	);
}

void AMA_AICharacterBase::UpdateHitAlpha(float DeltaTime)
{
	if (bIsDead)
	{
		return;
	}

	if (CurrentHitFlashAlpha <= 0.f) return;

	const float FadeSpeed = AIStats.HitFlashFadeDuration > 0.f
		? AIStats.HitFlashMaxAlpha / AIStats.HitFlashFadeDuration
		: AIStats.HitFlashMaxAlpha;
	CurrentHitFlashAlpha = FMath::Max(0.f, CurrentHitFlashAlpha - FadeSpeed * DeltaTime);

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), CurrentHitFlashAlpha);
		}
	}

	RefreshVisualTickEnabled();
}

void AMA_AICharacterBase::UpdateDeathVisual(float DeltaTime)
{
	if (!bIsDead)
	{
		return;
	}

	const float FadeDuration = FMath::Max(RagdollToDissolveDelay, 0.f) + FMath::Max(DissolveDuration, KINDA_SMALL_NUMBER);
	DeathVisualElapsed += FMath::Max(DeltaTime, 0.f);
	const float FadeAlpha = FMath::Clamp(DeathVisualElapsed / FadeDuration, 0.f, 1.f);
	ApplyDeathVisualFadeMaterialParameters(FadeAlpha);
}

void AMA_AICharacterBase::ApplyDeathVisualStaticMaterialParameters()
{
	const float Radius = FMath::Max(DeathProximityFadeRadius, 0.f);
	const float Softness = FMath::Max(DeathProximityFadeSoftness, 1.f);
	const float FlashAlpha = FMath::Clamp(DeathDimHitFlashAlpha, 0.f, 1.f);

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (!MID)
		{
			continue;
		}

		MID->SetVectorParameterValue(TEXT("HitFlashColor"), DeathDimHitFlashColor);
		MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), FlashAlpha);

		if (!PlayerProximityFadeEnabledParameterName.IsNone())
		{
			MID->SetScalarParameterValue(PlayerProximityFadeEnabledParameterName, 1.f);
		}
		if (!PlayerProximityFadeRadiusParameterName.IsNone())
		{
			MID->SetScalarParameterValue(PlayerProximityFadeRadiusParameterName, Radius);
		}
		if (!PlayerProximityFadeSoftnessParameterName.IsNone())
		{
			MID->SetScalarParameterValue(PlayerProximityFadeSoftnessParameterName, Softness);
		}
	}
}

void AMA_AICharacterBase::ApplyDeathVisualFadeMaterialParameters(float FadeAlpha)
{
	if (PlayerProximityFadeMinVisibilityParameterName.IsNone())
	{
		return;
	}

	const float ClampedFadeAlpha = FMath::Clamp(FadeAlpha, 0.f, 1.f);
	const float InitialMinVisibility = FMath::Clamp(PlayerProximityFadeMinVisibility, 0.f, 1.f);
	const float DeathMinVisibility = FMath::Lerp(InitialMinVisibility, 0.f, ClampedFadeAlpha);

	for (UMaterialInstanceDynamic* MID : DynamicMaterials)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(PlayerProximityFadeMinVisibilityParameterName, DeathMinVisibility);
		}
	}
}

float AMA_AICharacterBase::TakeDamage(
	float DamageAmount,
	const FDamageEvent& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser
)
{
	if (bIsDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const float FinalDamageAmount = DamageAmount * FMath::FRandRange(0.9f, 1.1f);

	TrackPlayerDamageInstigator(EventInstigator, DamageCauser);

	FVector HitLocation = GetActorLocation();
	FVector ShotFromDirection = FVector::ZeroVector;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamage = static_cast<const FPointDamageEvent&>(DamageEvent);
		HitLocation = PointDamage.HitInfo.ImpactPoint;
		ShotFromDirection = PointDamage.ShotDirection;

		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			FVector ClosestPoint;
			if (MeshComp->GetClosestPointOnCollision(HitLocation, ClosestPoint) >= 0.f)
			{
				HitLocation = ClosestPoint;
			}
		}
	}

	HandleDamageReceived(FinalDamageAmount, HitLocation, DamageEvent.DamageTypeClass);

	PlayHitSFX();
	PlayHitVFX(HitLocation, ShotFromDirection);

	Super::TakeDamage(FinalDamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (AIStats.Health <= 0.0f)
	{
		PlayDeathFeedback();
		Dead();
	}
	else
	{
		PlayDamageFeedback(FinalDamageAmount);
	}

	return FinalDamageAmount;
}

void AMA_AICharacterBase::HandleDamageReceived(float DamageAmount, const FVector& DamageNumberLocation, TSubclassOf<UDamageType> DamageTypeClass)
{
	AIStats.Health = FMath::Max(0.f, AIStats.Health - DamageAmount);

	SpawnDamageNumber(DamageAmount, DamageNumberLocation, DamageTypeClass);

	if (bIsBoss)
	{
		OnBossHealthChanged.Broadcast(AIStats.Health, AIStats.MaxHealth);
	}
	else
	{
		// 일반 적: 피격 시 체력바 잠깐 표시
		const bool bHadEnemyHealthBarWidget = EnemyHealthBarWidget != nullptr;
		CreateEnemyHealthBarWidget();
		if (!bHadEnemyHealthBarWidget && EnemyHealthBarWidget)
		{
			ConfigureEnemyHealthBarWidget();
		}
		if (EnemyHealthBarWidget)
		{
			EnemyHealthBarWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			UpdateEnemyHealthBarScreenPosition();
			EnemyHealthBarWidget->UpdateHealth(AIStats.Health, AIStats.MaxHealth);
			RefreshVisualTickEnabled();
		}
		GetWorldTimerManager().SetTimer(HealthBarHideTimerHandle, this, &AMA_AICharacterBase::HideEnemyHealthBar, HealthBarHideDelay, false);
	}

	TriggerHitFlash();
	TriggerHitScalePulse(DamageAmount);
	RefreshVisualTickEnabled();

	if (HitReactMontage)
	{
		PlayAnimMontage(HitReactMontage);
	}
}

void AMA_AICharacterBase::TrackPlayerDamageInstigator(AController* EventInstigator, AActor* DamageCauser)
{
	if (APawn* InstigatorPawn = EventInstigator ? EventInstigator->GetPawn() : nullptr)
	{
		if (AMA_CharacterBase* PlayerCharacter = Cast<AMA_CharacterBase>(InstigatorPawn))
		{
			LastDamageInstigatorCharacter = PlayerCharacter;
			return;
		}
	}

	if (APawn* DamageInstigator = DamageCauser ? DamageCauser->GetInstigator() : nullptr)
	{
		if (AMA_CharacterBase* PlayerCharacter = Cast<AMA_CharacterBase>(DamageInstigator))
		{
			LastDamageInstigatorCharacter = PlayerCharacter;
			return;
		}
	}

	LastDamageInstigatorCharacter = nullptr;
}

void AMA_AICharacterBase::PlayDamageFeedback(float DamageAmount)
{
	if (DamageAmount <= 0.f || AIStats.MaxHealth <= 0.f)
	{
		return;
	}

	const float DamageRatio = DamageAmount / AIStats.MaxHealth;
	if (DamageRatio <= MinFeedbackDamageRatio)
	{
		return;
	}

	const float RatioRange = FMath::Max(MaxFeedbackDamageRatio - MinFeedbackDamageRatio, KINDA_SMALL_NUMBER);
	const float FeedbackAlpha = FMath::Clamp((DamageRatio - MinFeedbackDamageRatio) / RatioRange, 0.f, 1.f);
	const float TimeDilation = FMath::Lerp(MinHitStopTimeDilation, MaxHitStopTimeDilation, FeedbackAlpha);
	const float Duration = FMath::Lerp(MinHitStopDuration, MaxHitStopDuration, FeedbackAlpha);
	const float ShakeScale = FMath::Lerp(MinCameraShakeScale, MaxCameraShakeScale, FeedbackAlpha);

	PlayFeedback(TimeDilation, Duration, ShakeScale);
}

void AMA_AICharacterBase::PlayDeathFeedback()
{
	PlayFeedback(DeathHitStopTimeDilation, DeathHitStopDuration, DeathCameraShakeScale);
}

void AMA_AICharacterBase::PlayFeedback(float TimeDilation, float Duration, float ShakeScale)
{
	if (Duration > 0.f)
	{
		UMA_EffectFunctionLibrary::PlayHitStop(this, TimeDilation, Duration);
	}

	if (!DamageCameraShakeClass || ShakeScale <= 0.f)
	{
		return;
	}

	const float ShakeDelay = FMath::Max(Duration * TimeDilation, 0.001f);
	FTimerHandle ShakeTimerHandle;
	GetWorldTimerManager().SetTimer(
		ShakeTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, ShakeScale]()
		{
			UMA_EffectFunctionLibrary::ShakeCamera(this, DamageCameraShakeClass, ShakeScale);
		}),
		ShakeDelay,
		false
	);
}

void AMA_AICharacterBase::HandlePointDamage(AActor* DamagedActor, float Damage, AController* InstigatedBy,
	FVector HitLocation, UPrimitiveComponent* HitComponent, FName BoneName, FVector ShotFromDirection,
	const UDamageType* DamageType, AActor* DamageCauser)
{
	FVector ClosestPoint;
	GetMesh()->GetClosestPointOnCollision(HitLocation, ClosestPoint);

	if (HitComponent)
	{
		PlayDecalVFX(ClosestPoint, ShotFromDirection.IsNearlyZero() ? GetActorRotation() : (-ShotFromDirection.GetSafeNormal()).Rotation());
	}

}

void AMA_AICharacterBase::HandleRadialDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	FVector Origin, const FHitResult& HitInfo, AController* InstigatedBy, AActor* DamageCauser)
{
	PlayDecalVFX(GetActorLocation(), GetActorRotation());

}

void AMA_AICharacterBase::PlayRandomSFX(const TArray<USoundBase*>& SFXArray) const
{
	if (SFXArray.IsEmpty()) return;

	USoundBase* Sound = SFXArray[FMath::RandRange(0, SFXArray.Num() - 1)];
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

void AMA_AICharacterBase::PlayRandomVFX(const TArray<TObjectPtr<UNiagaraSystem>>& VFXArray, const FVector& Location, const FRotator& Rotation, float Scale) const
{
	if (VFXArray.IsEmpty()) return;

	UNiagaraSystem* System = VFXArray[FMath::RandRange(0, VFXArray.Num() - 1)];
	if (System)
	{
		const FVector FinalScale = GetActorScale3D() * Scale;
		const FName ScaleParameter = ResolveAIVFXScaleParameterName(System);
		const bool bUseScaleParameter = !ScaleParameter.IsNone();

		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			System,
			Location,
			Rotation,
			bUseScaleParameter ? FVector::OneVector : FinalScale,
			true,
			!bUseScaleParameter,
			ENCPoolMethod::AutoRelease
		);

		if (NiagaraComp && bUseScaleParameter)
		{
			NiagaraComp->SetVariableFloat(ScaleParameter, GetAIVFXScaleScalar(FinalScale));
			NiagaraComp->Activate(true);
		}
	}
}

void AMA_AICharacterBase::PlayHitSFX()
{
	PlayRandomSFX(SFXSet.Hit);
}

void AMA_AICharacterBase::PlayHitVFX(const FVector& SpawnLocation, const FVector& ShotFromDirection)
{
	const FVector Direction = ShotFromDirection.IsNearlyZero() ? GetActorForwardVector() : -ShotFromDirection.GetSafeNormal();
	PlayRandomVFX(VFXSet.Hit, SpawnLocation, Direction.Rotation(), VFXSet.Scale);
}

void AMA_AICharacterBase::PlayDecalVFX(const FVector& SpawnLocation, const FRotator& Rotation)
{
	PlayRandomVFX(VFXSet.DecalHit, SpawnLocation, Rotation, VFXSet.Scale);
}

void AMA_AICharacterBase::BindDelegate()
{
	OnTakePointDamage.AddDynamic(this, &AMA_AICharacterBase::HandlePointDamage);
	OnTakeRadialDamage.AddDynamic(this, &AMA_AICharacterBase::HandleRadialDamage);
}

void AMA_AICharacterBase::HideEnemyHealthBar()
{
	if (EnemyHealthBarWidget)
	{
		EnemyHealthBarWidget->StartFadeOut();
	}
	RefreshVisualTickEnabled();
}

bool AMA_AICharacterBase::ShouldUseVisualTick() const
{
	if (bIsDead || bIsDissolving || bHitScalePulseActive || CurrentHitFlashAlpha > 0.f)
	{
		return true;
	}

	if (EnemyHealthBarWidget)
	{
		const ESlateVisibility Visibility = EnemyHealthBarWidget->GetVisibility();
		return Visibility != ESlateVisibility::Collapsed && Visibility != ESlateVisibility::Hidden;
	}

	return false;
}

void AMA_AICharacterBase::RefreshVisualTickEnabled()
{
	const bool bShouldTick = ShouldUseVisualTick();
	if (IsActorTickEnabled() != bShouldTick)
	{
		SetActorTickEnabled(bShouldTick);
	}
}

void AMA_AICharacterBase::SpawnDamageNumber(float Damage, const FVector& SpawnWorldLocation, TSubclassOf<UDamageType> DamageTypeClass)
{
	if (!DamageNumberWidgetClass) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) return;

	UMA_DamageNumberWidget* Widget = CreateWidget<UMA_DamageNumberWidget>(PC, DamageNumberWidgetClass);
	if (!Widget) return;

	const float Scale = FMath::Clamp(1.0f + Damage / (AIStats.MaxHealth * 0.5f), 1.0f, 2.0f);
	const FVector2D RandomOffset2D = FMath::RandPointInCircle(DamageNumberRandomOffsetRadius);
	const FVector DamageNumberLocation = SpawnWorldLocation + FVector(RandomOffset2D.X, RandomOffset2D.Y, 0.f);

	Widget->SetDamage(Damage);
	Widget->SetDamageScale(Scale);
	Widget->SetDamageType(DamageTypeClass);
	Widget->SetSpawnWorldPos(DamageNumberLocation);
	Widget->AddToViewport();
	Widget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
}

void AMA_AICharacterBase::HandleRoomTransitionCleanup_Implementation()
{
	Destroy();
}
