// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/Components/MA_CombatComponent.h"

#include "Player/Data/MA_AttackStyleDataAsset.h"
#include "Player/Data/MA_EffectRegistryDataAsset.h"
#include "Player/Data/MA_PassiveEffectRegistryDataAsset.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "NiagaraComponent.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

namespace
{
UAnimMontage* SelectRandomMontage(const TArray<TObjectPtr<UAnimMontage>>& Montages)
{
	int32 ValidMontageCount = 0;
	for (const TObjectPtr<UAnimMontage>& Montage : Montages)
	{
		if (Montage)
		{
			++ValidMontageCount;
		}
	}

	if (ValidMontageCount <= 0)
	{
		return nullptr;
	}

	int32 SelectedIndex = FMath::RandHelper(ValidMontageCount);
	for (const TObjectPtr<UAnimMontage>& Montage : Montages)
	{
		if (!Montage)
		{
			continue;
		}

		if (SelectedIndex == 0)
		{
			return Montage.Get();
		}

		--SelectedIndex;
	}

	return nullptr;
}
}

bool FMAProjectileFireOneShotModifier::IsNeutral() const
{
	return FMath::IsNearlyEqual(DamageMultiplier, 1.f)
		&& FMath::IsNearlyEqual(ProjectileSpeedMultiplier, 1.f)
		&& FMath::IsNearlyEqual(RangeMultiplier, 1.f)
		&& FMath::IsNearlyEqual(ProjectileScaleMultiplier, 1.f)
		&& ProjectileCountAdd == 0
		&& FMath::IsNearlyZero(SpreadAngleAdd)
		&& PierceAdd == 0;
}

namespace
{
USoundBase* SelectRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds)
{
	int32 ValidSoundCount = 0;
	for (const TObjectPtr<USoundBase>& Sound : Sounds)
	{
		if (Sound)
		{
			++ValidSoundCount;
		}
	}

	if (ValidSoundCount <= 0)
	{
		return nullptr;
	}

	int32 SelectedIndex = FMath::RandHelper(ValidSoundCount);
	for (const TObjectPtr<USoundBase>& Sound : Sounds)
	{
		if (!Sound)
		{
			continue;
		}

		if (SelectedIndex == 0)
		{
			return Sound.Get();
		}

		--SelectedIndex;
	}

	return nullptr;
}

bool CombatNiagaraSystemHasFloatParameter(UNiagaraSystem* System, const FName ParameterName)
{
	if (!System || ParameterName.IsNone())
	{
		return false;
	}

	TArray<FNiagaraVariable> ExposedParams;
	System->GetExposedParameters().GetParameters(ExposedParams);
	return ExposedParams.ContainsByPredicate(
		[ParameterName](const FNiagaraVariable& Var)
		{
			const FString Name = Var.GetName().ToString();
			return Name == ParameterName.ToString() || Name == FString::Printf(TEXT("User.%s"), *ParameterName.ToString());
		}
	);
}

void ApplyChargeVFXScale(UNiagaraComponent* NiagaraComp, const float Scale)
{
	if (!NiagaraComp)
	{
		return;
	}

	static const FName ScaleParameterName(TEXT("Scale"));
	if (CombatNiagaraSystemHasFloatParameter(NiagaraComp->GetAsset(), ScaleParameterName))
	{
		NiagaraComp->SetVariableFloat(ScaleParameterName, Scale);
		NiagaraComp->SetRelativeScale3D(FVector::OneVector);
		return;
	}

	NiagaraComp->SetRelativeScale3D(FVector(Scale));
}
}

// Sets default values for this component's properties
UMA_CombatComponent::UMA_CombatComponent()
{
	// 패시브 효과의 OnTick 지원을 위해 활성화. 실제 Tick은 NeedsTick() 효과가 있을 때만 동작.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMA_CombatComponent::BeginPlay()
{
	Super::BeginPlay();

	Character = GetOwnerCharacter();
	PlayerState = GetMAPlayerState();

	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatComponent : PlayerState is NULL"));
	}

	if (!Character)
	{
		UE_LOG(LogTemp, Error, TEXT("CombatComponent : Character is NULL"));
	}

	BindDelegates();
	ResolveAttackStyleFromTags();
}

void UMA_CombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PlayerState)
	{
		PlayerState->OnPersistentTagsChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UMA_CombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!Character)
	{
		return;
	}

	for (UMA_PassiveEffect* Effect : ActivePassiveEffects)
	{
		if (Effect && Effect->NeedsTick())
		{
			Effect->OnTick(DeltaTime, Character);
		}
	}

	if (IsChargeMontageActive())
	{
		const float MaxChargeTime = ComputeMaxChargeTime();
		ChargeElapsedTime = FMath::Min(ChargeElapsedTime + DeltaTime, MaxChargeTime);
		const float ChargeRatio = (MaxChargeTime > KINDA_SMALL_NUMBER)
			? ChargeElapsedTime / MaxChargeTime
			: 1.f;
		UpdateChargeVFX(ChargeRatio);

		if (ChargeElapsedTime >= MaxChargeTime)
		{
			ExecuteChargeRelease();
			return;
		}

		if (bWantsToFireCharge && ChargeElapsedTime >= CurrentAttackStyle.ChargeSettings.MinChargeTime)
		{
			ExecuteChargeRelease();
		}
	}
}

const FMAResolvedAttackStyle& UMA_CombatComponent::GetCurrentAttackStyle() const
{
	return CurrentAttackStyle;
}

UAnimMontage* UMA_CombatComponent::GetCurrentAttackMontage() const
{
	return CurrentAttackStyle.AttackMontage;
}

bool UMA_CombatComponent::TryStartAttack()
{
	if (!Character)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] TryStartAttack: Character is NULL"));
		return false;
	}

	if (Character->HasEffectiveTag(FGameplayTag::RequestGameplayTag("State.CC.CantAttack"))) return false;
	if (CurrentAttackStyle.bIsChargeAttack) return false;

	if (!CurrentAttackStyle.AttackMontages.IsEmpty())
	{
		CurrentAttackStyle.AttackMontage = CurrentAttackStyle.AttackMontages[FMath::RandHelper(CurrentAttackStyle.AttackMontages.Num())].Get();
	}
	UAnimMontage* Montage = CurrentAttackStyle.AttackMontage;
	if (!Montage)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CombatComponent] TryStartAttack: AttackMontage is NULL on %s — AttackStyleData 또는 매칭 Entry를 확인하세요."), *Character->GetName());
		return false;
	}

	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] TryStartAttack: PlayerState is NULL on %s"), *Character->GetName());
		return false;
	}

	if (!PlayAttackMontage(Montage)) return false;

	if (Character->AttackIntersectionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), Character->AttackIntersectionVFX,
			Character->GetIntersection(), FRotator::ZeroRotator,
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease
		);
	}

	return true;
}

AMA_PlayerStateBase* UMA_CombatComponent::GetMAPlayerState() const
{
	// BeginPlay 이전에 호출될 수 있으므로 Character 캐시 변수 대신 직접 조회
	const AMA_CharacterBase* Chara = GetOwner<AMA_CharacterBase>();
	if (!Chara)
	{
		return nullptr;
	}

	return Chara->GetMAPlayerState();
}

AMA_CharacterBase* UMA_CombatComponent::GetOwnerCharacter() const
{
	return Cast<AMA_CharacterBase>(GetOwner());
}

void UMA_CombatComponent::ResolveAttackStyleFromTags(const FGameplayTag InTag, bool bAdded)
{
	CurrentAttackStyle = FMAResolvedAttackStyle();

	if (!AttackStyleData)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] ResolveAttackStyleFromTags: AttackStyleData가 설정되지 않았습니다. Blueprint에서 AttackStyleData를 할당하세요."));
		return;
	}

	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] ResolveAttackStyleFromTags: PlayerState가 NULL입니다."));
		return;
	}

	int32 BestPriority = TNumericLimits<int32>::Lowest();
	const FMAAttackStyleEntry* BestEntry = nullptr;

	for (const FMAAttackStyleEntry& Entry : AttackStyleData->Entries)
	{
		if (!PlayerState->HasAllPersistentTags(Entry.RequiredTags))
		{
			continue;
		}

		if (Entry.Priority > BestPriority)
		{
			BestPriority = Entry.Priority;
			BestEntry = &Entry;
		}
	}

	if (!BestEntry)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CombatComponent] ResolveAttackStyleFromTags: 현재 태그에 매칭되는 AttackStyleEntry가 없습니다. 공격 스타일이 초기화 상태로 유지됩니다."));
		RebuildActiveEffects();
		return;
	}

	CurrentAttackStyle.AttackMontages      = BestEntry->AttackMontages;
	CurrentAttackStyle.AttackMontage       = CurrentAttackStyle.AttackMontages.IsEmpty()
		? nullptr
		: CurrentAttackStyle.AttackMontages[FMath::RandHelper(CurrentAttackStyle.AttackMontages.Num())].Get();
	CurrentAttackStyle.ProjectileClass     = BestEntry->ProjectileClass;
	CurrentAttackStyle.bUseMouseTargeting  = BestEntry->bUseMouseTargeting;
	CurrentAttackStyle.bUseAimAssist       = BestEntry->bUseAimAssist;
	CurrentAttackStyle.TotalDamageModifier = BestEntry->TotalDamageModifier;
	CurrentAttackStyle.bIsChargeAttack     = BestEntry->bIsChargeAttack;
	CurrentAttackStyle.ChargeSettings      = BestEntry->ChargeSettings;

	RebuildActiveEffects();
}

void UMA_CombatComponent::FireProjectile(FName InMuzzleSocketName)
{
	OnAttackFired.Broadcast();

	Character->PlayAttackSFX();

	if (!Character->GetMesh())
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] FireProjectile: SkeletalMesh가 NULL입니다."));
		return;
	}

	const FMAPlayerStatSet& Stats = PlayerState->GetFinalStats();
	const FVector SpawnLocation = Character->GetMesh()->GetSocketLocation(InMuzzleSocketName);
	int32 Count                 = FMath::Max(1, Stats.ProjectileCount);
	float SpreadAngle           = Stats.SpreadAngle;

	// 기본 조준 방향: Intersection 기준, 오토에임이 있으면 보정된 공격 조준점 기준
	const FVector AimPoint = Character->GetResolvedAttackAimPoint();
	FVector AimDirection = AimPoint - SpawnLocation;
	AimDirection.Z = 0.f;
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = Character->GetActorForwardVector();
		AimDirection.Z = 0.f;
	}
	AimDirection.Normalize();

	float TargetDistance = Stats.Range;

	if (CurrentAttackStyle.bUseMouseTargeting)
	{
		const FVector MouseLocation = Character->GetIntersection();

		FVector MouseDirection = MouseLocation - SpawnLocation;
		MouseDirection.Z = 0.f;

		if (!MouseDirection.IsNearlyZero())
		{
			MouseDirection.Normalize();
			const float MaxAimAngle = 45.f;
			const float DeltaYaw    = FMath::FindDeltaAngleDegrees(AimDirection.Rotation().Yaw, MouseDirection.Rotation().Yaw);
			const float ClampedYaw  = FMath::Clamp(DeltaYaw, -MaxAimAngle, MaxAimAngle);
			AimDirection = FRotator(0.f, AimDirection.Rotation().Yaw + ClampedYaw, 0.f).Vector();
		}

		FVector ToMouse = MouseLocation - SpawnLocation;
		ToMouse.Z = 0.f;
		TargetDistance = FMath::Min(ToMouse.Size(), Stats.Range);
	}

	FMAProjectileInitParams Params = (PendingChargeRatio > 0.f)
		? BuildChargeProjectileParams(PendingChargeRatio)
		: BuildBaseProjectileParams();
	PendingChargeRatio = 0.f;
	ApplyPendingProjectileFireModifier(Params, Count, SpreadAngle);
	ApplyOneShotPassiveProjectileModifiers(Params, Count, SpreadAngle);
	const FMAProjectileInitParams PassiveSourceParams = Params;

	FMAAdditionalProjectileFireContext FireContext;
	FireContext.ProjectileClass = CurrentAttackStyle.ProjectileClass;
	FireContext.SourceParams = PassiveSourceParams;
	FireContext.SpawnLocation = SpawnLocation;
	FireContext.AimDirection = AimDirection;
	FireContext.TargetDistance = TargetDistance;
	FireContext.SourceProjectileCount = Count;
	FireContext.SourceSpreadAngle = SpreadAngle;
	FireContext.bUseTargetLocation = CurrentAttackStyle.bUseMouseTargeting;

	TArray<FMAProjectileVolleySlot> VolleySlots;
	VolleySlots.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		FMAProjectileVolleySlot Slot;
		Slot.ProjectileClass = CurrentAttackStyle.ProjectileClass;
		Slot.Params = Params;
		VolleySlots.Add(Slot);
	}
	CollectPassiveProjectileVolleySlots(FireContext, VolleySlots, SpreadAngle);

	for (int32 SlotIndex = VolleySlots.Num() - 1; SlotIndex > 0; --SlotIndex)
	{
		const int32 SwapIndex = FMath::RandRange(0, SlotIndex);
		if (SwapIndex != SlotIndex)
		{
			VolleySlots.Swap(SlotIndex, SwapIndex);
		}
	}

	const int32 VolleyCount = FMath::Max(1, VolleySlots.Num());
	for (int32 i = 0; i < VolleySlots.Num(); ++i)
	{
		float OffsetYaw = 0.f;
		if (VolleyCount > 1)
		{
			const float Step = SpreadAngle / static_cast<float>(VolleyCount);
			OffsetYaw = -SpreadAngle * 0.5f + Step * (static_cast<float>(i) + 0.5f);
		}

		const FVector FinalDirection = FRotator(0.f, OffsetYaw, 0.f).RotateVector(AimDirection);
		FMAProjectileInitParams SlotParams = VolleySlots[i].Params;

		if (CurrentAttackStyle.bUseMouseTargeting)
		{
			SlotParams.TargetLocation = SpawnLocation + FinalDirection * TargetDistance;
		}

		SpawnProjectileAt(VolleySlots[i].ProjectileClass, FTransform(FinalDirection.Rotation(), SpawnLocation), SlotParams);
	}

	NotifyPassiveProjectileFireCompleted(FireContext);
}

bool UMA_CombatComponent::FireSkillProjectile(const FMASkillProjectileFireParams& FireParams)
{
	if (!Character)
	{
		Character = GetOwnerCharacter();
	}
	if (!PlayerState)
	{
		PlayerState = GetMAPlayerState();
	}

	if (!Character || !PlayerState)
	{
		return false;
	}

	TSubclassOf<AMA_ProjectileBase> ProjectileClass = FireParams.ProjectileClass;
	if (!ProjectileClass)
	{
		ProjectileClass = CurrentAttackStyle.ProjectileClass;
	}
	if (!ProjectileClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CombatComponent] FireSkillProjectile: ProjectileClass is NULL on %s"), *Character->GetName());
		return false;
	}

	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	FVector SpawnLocation = Character->GetActorLocation();
	if (MeshComp)
	{
		SpawnLocation = MeshComp->GetComponentLocation();
		if (!FireParams.MuzzleSocketName.IsNone() && MeshComp->DoesSocketExist(FireParams.MuzzleSocketName))
		{
			SpawnLocation = MeshComp->GetSocketLocation(FireParams.MuzzleSocketName);
		}
	}

	FVector AimDirection = Character->GetActorForwardVector();
	AimDirection.Z = 0.f;
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = FVector::ForwardVector;
	}
	AimDirection.Normalize();

	float TargetDistance = PlayerState->GetFinalStats().Range * FireParams.RangeMultiplier;
	if (FireParams.bUseAimWorldLocation)
	{
		FVector ToAim = FireParams.AimWorldLocation - SpawnLocation;
		ToAim.Z = 0.f;
		if (!ToAim.IsNearlyZero())
		{
			AimDirection = ToAim.GetSafeNormal();
			TargetDistance = FMath::Min(ToAim.Size(), TargetDistance);
		}
	}

	FMAProjectileInitParams Params;
	const FMAPlayerStatSet& Stats = PlayerState->GetFinalStats();
	Params.Damage = Stats.Damage * FireParams.DamageMultiplier;
	Params.ProjectileSpeed = Stats.ProjectileSpeed * FireParams.ProjectileSpeedMultiplier;
	Params.Range = Stats.Range * FireParams.RangeMultiplier;
	Params.Scale = Stats.ProjectileScale * FireParams.ProjectileScaleMultiplier;
	Params.Pierce = Stats.Pierce + FireParams.PierceAdd;
	Params.Material = PlayerState->GetFinalColor();
	Params.CollisionProfileName = FName("PlayerProjectile");
	Params.SourceType = EMAProjectileSourceType::PlayerDirect;
	if (FireParams.bIncludeProjectileEffects)
	{
		Params.Effects = ActiveEffects;
	}

	const int32 Count = FMath::Max(1, FireParams.ProjectileCount);
	const float SpreadAngle = FMath::Max(0.f, FireParams.SpreadAngle);
	bool bSpawnedAnyProjectile = false;

	for (int32 i = 0; i < Count; ++i)
	{
		float OffsetYaw = 0.f;
		if (Count > 1)
		{
			const float Step = SpreadAngle / static_cast<float>(Count);
			OffsetYaw = -SpreadAngle * 0.5f + Step * (static_cast<float>(i) + 0.5f);
		}

		const FVector FinalDirection = FRotator(0.f, OffsetYaw, 0.f).RotateVector(AimDirection);
		Params.TargetLocation = SpawnLocation + FinalDirection * TargetDistance;
		bSpawnedAnyProjectile |= SpawnProjectileAt(ProjectileClass, FTransform(FinalDirection.Rotation(), SpawnLocation), Params) != nullptr;
	}

	return bSpawnedAnyProjectile;
}

void UMA_CombatComponent::SetNextProjectileFireModifier(const FMAProjectileFireOneShotModifier& Modifier)
{
	PendingProjectileFireModifier = Modifier;
	bHasPendingProjectileFireModifier = !Modifier.IsNeutral();
}

void UMA_CombatComponent::ClearNextProjectileFireModifier()
{
	PendingProjectileFireModifier = FMAProjectileFireOneShotModifier();
	bHasPendingProjectileFireModifier = false;
}

void UMA_CombatComponent::BindDelegates()
{
	if (!PlayerState)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] BindDelegates: PlayerState가 NULL입니다 — OnPersistentTagsChanged 바인딩 실패. 공격 스타일이 갱신되지 않습니다."));
		return;
	}
	PlayerState->OnPersistentTagsChanged.RemoveAll(this);
	PlayerState->OnPersistentTagsChanged.AddUObject(this, &UMA_CombatComponent::ResolveAttackStyleFromTags);
}

void UMA_CombatComponent::RebuildActiveEffects()
{
	if (!PlayerState)
	{
		return;
	}

	if (bEnableLegacyEffectRegistry && ProjectileEffectRegistry && !ProjectileEffectRegistry->Entries.IsEmpty())
	{
		const FGameplayTagContainer& Tags = PlayerState->GetPersistentTags();

		// 제거: Registry 태그 출처가 있는 효과만 태그 상실 시 비활성화한다.
		// Reward payload가 modifier만 직접 스택한 효과는 SourceEffectTag가 비어 있으므로 유지된다.
		for (int32 i = ActiveEffects.Num() - 1; i >= 0; --i)
		{
			UMA_ProjectileEffect* Effect = ActiveEffects[i];
			if (!Effect)
			{
				ActiveEffects.RemoveAt(i);
				continue;
			}

			const FGameplayTag SourceTag = Effect->GetSourceEffectTag();
			if (SourceTag.IsValid() && !Tags.HasTag(SourceTag))
			{
				Effect->OnDeactivated(Character);
				ActiveEffects.RemoveAt(i);
			}
		}

		for (const auto& Pair : ProjectileEffectRegistry->Entries)
		{
			if (!Pair.Value || !Tags.HasTag(Pair.Key))
			{
				continue;
			}

			// 이미 같은 Registry 태그의 인스턴스가 있으면 유지 (StackEffect로 누적된 값 보존)
			const bool bAlreadyExists = ActiveEffects.ContainsByPredicate(
				[&](const TObjectPtr<UMA_ProjectileEffect>& E)
				{
					if (!E)
					{
						return false;
					}

					return E->GetSourceEffectTag().IsValid()
						? E->GetSourceEffectTag() == Pair.Key
						: E->IsA(Pair.Value);
				}
			);

			if (!bAlreadyExists)
			{
				// 태그가 생겼지만 아직 인스턴스가 없는 경우에만 생성 (CDO 기본값 = 0)
				if (UMA_ProjectileEffect* Effect = NewObject<UMA_ProjectileEffect>(GetOwner(), Pair.Value))
				{
					Effect->SetSourceEffectTag(Pair.Key);
					Effect->OnActivated(Character);
					ActiveEffects.Add(Effect);
				}
			}
		}
	}

	RebuildActivePassiveEffects();
}

void UMA_CombatComponent::RebuildActivePassiveEffects()
{
	if (!PlayerState || !bEnableLegacyEffectRegistry || !PassiveEffectRegistry || PassiveEffectRegistry->Entries.IsEmpty())
	{
		RefreshComponentTick();
		return;
	}

	const FGameplayTagContainer& Tags = PlayerState->GetPersistentTags();

	// 제거: 태그가 없어진 효과 비활성화 후 제거
	for (int32 i = ActivePassiveEffects.Num() - 1; i >= 0; --i)
	{
		UMA_PassiveEffect* Effect = ActivePassiveEffects[i];
		if (!Effect)
		{
			ActivePassiveEffects.RemoveAt(i);
			continue;
		}

		bool bShouldBeActive = false;
		for (const auto& Pair : PassiveEffectRegistry->Entries)
		{
			const bool bMatchesEntry = Effect->GetSourceEffectTag().IsValid()
				? Effect->GetSourceEffectTag() == Pair.Key
				: Effect->IsA(Pair.Value);

			if (bMatchesEntry && Tags.HasTag(Pair.Key))
			{
				bShouldBeActive = true;
				break;
			}
		}

		if (!bShouldBeActive)
		{
			Effect->OnDeactivated(Character);
			ActivePassiveEffects.RemoveAt(i);
		}
	}

	// 추가: 태그가 생겼는데 인스턴스가 없는 효과 생성 후 활성화
	for (const auto& Pair : PassiveEffectRegistry->Entries)
	{
		if (!Pair.Value || !Tags.HasTag(Pair.Key))
		{
			continue;
		}

		const bool bAlreadyExists = ActivePassiveEffects.ContainsByPredicate(
			[&](const TObjectPtr<UMA_PassiveEffect>& E)
			{
				if (!E)
				{
					return false;
				}

				return E->GetSourceEffectTag().IsValid()
					? E->GetSourceEffectTag() == Pair.Key
					: E->IsA(Pair.Value);
			}
		);

		if (!bAlreadyExists)
		{
			if (UMA_PassiveEffect* Effect = NewObject<UMA_PassiveEffect>(GetOwner(), Pair.Value))
			{
				Effect->SetSourceEffectTag(Pair.Key);
				Effect->OnActivated(Character);
				ActivePassiveEffects.Add(Effect);
			}
		}
	}

	RefreshComponentTick();
}

void UMA_CombatComponent::StackEffect(TSubclassOf<UMA_ProjectileEffect> EffectClass, const UMA_ProjectileEffect* Modifier)
{
	if (!EffectClass || !Modifier)
	{
		return;
	}

	for (TObjectPtr<UMA_ProjectileEffect>& Effect : ActiveEffects)
	{
		if (!Effect)
		{
			continue;
		}

		if (Effect->IsA(EffectClass))
		{
			UE_LOG(LogTemp, Verbose, TEXT("StackEffect Existing: %s"), *Effect->GetClass()->GetName());
			Effect->AddStack(Modifier);
			return;
		}
	}

	if (UMA_ProjectileEffect* NewEffect = NewObject<UMA_ProjectileEffect>(GetOwner(), EffectClass))
	{
		UE_LOG(LogTemp, Verbose, TEXT("StackEffect New: %s"), *NewEffect->GetClass()->GetName());
		NewEffect->OnActivated(Character);
		NewEffect->AddStack(Modifier);
		ActiveEffects.Add(NewEffect);
	}
}

void UMA_CombatComponent::StackPassiveEffect(TSubclassOf<UMA_PassiveEffect> EffectClass, const UMA_PassiveEffect* Modifier)
{
	if (!EffectClass || !Modifier)
	{
		return;
	}

	// 기존 인스턴스에 누적
	for (TObjectPtr<UMA_PassiveEffect>& Effect : ActivePassiveEffects)
	{
		if (!Effect)
		{
			continue;
		}

		if (Effect->IsA(EffectClass))
		{
			Effect->AddStack(Modifier);
			return;
		}
	}

	// 인스턴스가 없으면 생성 + 활성화 (RebuildActivePassiveEffects보다 먼저 호출된 경우)
	if (UMA_PassiveEffect* NewEffect = NewObject<UMA_PassiveEffect>(GetOwner(), EffectClass))
	{
		NewEffect->OnActivated(Character);
		NewEffect->AddStack(Modifier);
		ActivePassiveEffects.Add(NewEffect);

		if (NewEffect->NeedsTick())
		{
			RefreshComponentTick();
		}
	}
}

void UMA_CombatComponent::DeactivateAllPassiveEffects()
{
	for (UMA_PassiveEffect* Effect : ActivePassiveEffects)
	{
		if (Effect)
		{
			Effect->OnDeactivated(Character);
		}
	}

	ActivePassiveEffects.Empty();
	RefreshComponentTick();
}

// ─────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────

FMAProjectileInitParams UMA_CombatComponent::BuildBaseProjectileParams() const
{
	const FMAPlayerStatSet& Stats = PlayerState->GetFinalStats();

	FMAProjectileInitParams Params;
	Params.Damage            = Stats.Damage * CurrentAttackStyle.TotalDamageModifier;
	Params.ProjectileSpeed   = Stats.ProjectileSpeed;
	Params.Range             = Stats.Range;
	Params.Scale             = Stats.ProjectileScale;
	Params.Pierce            = Stats.Pierce;
	Params.Material          = PlayerState->GetFinalColor();
	Params.CollisionProfileName = FName("PlayerProjectile");
	Params.SourceType        = EMAProjectileSourceType::PlayerDirect;

	Params.Effects = ActiveEffects;

	return Params;
}

AMA_ProjectileBase* UMA_CombatComponent::SpawnProjectileAt(const FTransform& SpawnTransform, const FMAProjectileInitParams& Params) const
{
	return SpawnProjectileAt(CurrentAttackStyle.ProjectileClass, SpawnTransform, Params);
}

AMA_ProjectileBase* UMA_CombatComponent::SpawnProjectileAt(TSubclassOf<AMA_ProjectileBase> ProjectileClass, const FTransform& SpawnTransform, const FMAProjectileInitParams& Params) const
{
	if (!ProjectileClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] SpawnProjectileAt: ProjectileClass가 NULL입니다. AttackStyleData의 Entry에서 ProjectileClass를 설정하세요."));
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = GetOwnerCharacter();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_ProjectileBase* Projectile = GetWorld()->SpawnActor<AMA_ProjectileBase>(
		ProjectileClass, SpawnTransform, SpawnParams
	);

	if (!Projectile)
	{
		UE_LOG(LogTemp, Error, TEXT("[CombatComponent] SpawnProjectileAt: 발사체 스폰 실패 — 위치: %s"), *SpawnTransform.GetLocation().ToString());
		return nullptr;
	}

	Projectile->InitializeProjectile(Params);
	return Projectile;
}

// ─────────────────────────────────────────────────────────────
//  Charge Attack
// ─────────────────────────────────────────────────────────────

void UMA_CombatComponent::TryStartCharge()
{
	if (!Character || !PlayerState) return;
	if (!CurrentAttackStyle.bIsChargeAttack) return;

	static const FGameplayTag CantAttackTag = FGameplayTag::RequestGameplayTag("State.CC.CantAttack");
	if (Character->HasEffectiveTag(CantAttackTag)) return;

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance) return;

	if (IsChargeMontageActive()) return;

	// 릴리즈 후 AttackMontage 재생 중이면 재차지 방지 (NotifyState 전환 공백 대응)
	if (AnimInstance->Montage_IsActive(CurrentAttackStyle.AttackMontage)) return;

	ChargeElapsedTime     = 0.f;
	bWantsToFireCharge    = false;
	StopChargeVFX();

	ActiveChargeMontage = SelectRandomMontage(CurrentAttackStyle.ChargeSettings.ChargeMontages);

	if (UAnimMontage* ChargeMontage = ActiveChargeMontage)
	{
		// 몽타주가 MaxChargeTime에 정확히 끝나도록 PlayRate 계산
		const float MaxChargeTime = ComputeMaxChargeTime();
		const float MontageLength = ChargeMontage->GetPlayLength();
		const float PlayRate = (MaxChargeTime > 0.f && MontageLength > 0.f)
			? MontageLength / MaxChargeTime
			: 1.f;
		// ChargeMontage BlendOut은 에셋 기본값을 그대로 사용하던 기존 동작.
		ChargeMontage->BlendOut.SetBlendTime(0.f);
		AnimInstance->Montage_Play(ChargeMontage, PlayRate);
		StartChargeVFX();
	}

	// State.Action.Charge 태그는 ChargeMontage의 AnimNotifyState_AddRuntimeTag가 관리
	RefreshComponentTick();
}

void UMA_CombatComponent::TryReleaseCharge()
{
	if (!Character || !IsChargeMontageActive()) return;

	if (ChargeElapsedTime >= CurrentAttackStyle.ChargeSettings.MinChargeTime)
	{
		ExecuteChargeRelease();
	}
	else
	{
		// 최소 차지 시간 미달 — Tick에서 MinChargeTime 도달 시 자동 발사
		bWantsToFireCharge = true;
	}
}

void UMA_CombatComponent::ExecuteChargeRelease()
{
	const float ChargeRatio = FMath::Clamp(ChargeElapsedTime / ComputeMaxChargeTime(), 0.f, 1.f);

	ChargeElapsedTime     = 0.f;
	bWantsToFireCharge    = false;
	PendingChargeRatio    = ChargeRatio;
	StopChargeVFX();

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	UAnimMontage* ChargeMontage = ActiveChargeMontage;
	ActiveChargeMontage = nullptr;

	// 몽타주 정지 → AnimNotifyState_AddRuntimeTag의 NotifyEnd가 State.Action.Charge 태그 제거
	if (AnimInstance && ChargeMontage && AnimInstance->Montage_IsActive(ChargeMontage))
	{
		// AnimInstance->Montage_Stop(0.1f, ChargeMontage);
		AnimInstance->Montage_Stop(0.f, ChargeMontage);
	}

	// 일반 공격과 동일하게 AttackMontage 재생 → AnimNotify_FireProjectile이 FireProjectile 호출
	if (!CurrentAttackStyle.AttackMontages.IsEmpty())
	{
		CurrentAttackStyle.AttackMontage = CurrentAttackStyle.AttackMontages[FMath::RandHelper(CurrentAttackStyle.AttackMontages.Num())].Get();
	}
	if (!PlayAttackMontage(CurrentAttackStyle.AttackMontage))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CombatComponent] ExecuteChargeRelease: AttackMontage 재생 실패."));
		PendingChargeRatio = 0.f;
	}

	if (Character->AttackIntersectionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), Character->AttackIntersectionVFX,
			Character->GetIntersection(), FRotator::ZeroRotator,
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease
		);
	}

	if (ChargeRatio >= 1.f)
	{
		const FName SocketName = CurrentAttackStyle.ChargeSettings.FullChargeVFXSocketName;
		const USkeletalMeshComponent* MeshComp = Character->GetMesh();
		const bool bUseSocket = MeshComp && !SocketName.IsNone() && MeshComp->DoesSocketExist(SocketName);
		const FVector FullChargeLocation = bUseSocket
			? MeshComp->GetSocketLocation(SocketName)
			: Character->GetActorLocation();
		const FRotator FullChargeRotation = bUseSocket
			? MeshComp->GetSocketRotation(SocketName)
			: Character->GetActorRotation();

		if (UNiagaraSystem* VFX = CurrentAttackStyle.ChargeSettings.FullChargeVFX)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(), VFX,
				FullChargeLocation, FullChargeRotation,
				FVector::OneVector,
				true,
				true,
				ENCPoolMethod::AutoRelease
			);
		}

		if (USoundBase* SFX = SelectRandomSound(CurrentAttackStyle.ChargeSettings.FullChargeSFX))
		{
			UGameplayStatics::PlaySoundAtLocation(this, SFX, FullChargeLocation);
		}
	}

	RefreshComponentTick();
}

float UMA_CombatComponent::ComputeMaxChargeTime() const
{
	if (!PlayerState) return CurrentAttackStyle.ChargeSettings.MaxChargeTimeAtBaseSpeed;

	const FMAChargeSettings& CS = CurrentAttackStyle.ChargeSettings;
	const float AttackSpeed = FMath::Max(PlayerState->GetFinalStats().AttackSpeed, KINDA_SMALL_NUMBER);
	return CS.MaxChargeTimeAtBaseSpeed / AttackSpeed;
}

FMAProjectileInitParams UMA_CombatComponent::BuildChargeProjectileParams(float ChargeRatio) const
{
	FMAProjectileInitParams Params = BuildBaseProjectileParams();
	const FMAChargeSettings& CS = CurrentAttackStyle.ChargeSettings;

	const float CurvedRatio = CS.ChargeCurve
		? FMath::Clamp(CS.ChargeCurve->GetFloatValue(ChargeRatio), 0.f, 1.f)
		: ChargeRatio;

	Params.Damage          *= FMath::Lerp(CS.MinDamageMultiplier,          CS.MaxDamageMultiplier,          CurvedRatio);
	Params.ProjectileSpeed *= FMath::Lerp(CS.MinProjectileSpeedMultiplier, CS.MaxProjectileSpeedMultiplier, CurvedRatio);
	Params.Range           *= FMath::Lerp(CS.MinRangeMultiplier,           CS.MaxRangeMultiplier,           CurvedRatio);
	Params.Scale           *= FMath::Lerp(CS.MinScaleMultiplier,           CS.MaxScaleMultiplier,           CurvedRatio);

	return Params;
}

void UMA_CombatComponent::ApplyPendingProjectileFireModifier(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	if (!bHasPendingProjectileFireModifier)
	{
		return;
	}

	const FMAProjectileFireOneShotModifier Modifier = PendingProjectileFireModifier;
	ClearNextProjectileFireModifier();

	Params.Damage *= Modifier.DamageMultiplier;
	Params.ProjectileSpeed *= Modifier.ProjectileSpeedMultiplier;
	Params.Range *= Modifier.RangeMultiplier;
	Params.Scale *= Modifier.ProjectileScaleMultiplier;
	Params.Pierce += Modifier.PierceAdd;
	ProjectileCount = FMath::Max(1, ProjectileCount + Modifier.ProjectileCountAdd);
	SpreadAngle = FMath::Max(0.f, SpreadAngle + Modifier.SpreadAngleAdd);
}

void UMA_CombatComponent::StartChargeVFX()
{
	StopChargeVFX();

	const FMAChargeSettings& CS = CurrentAttackStyle.ChargeSettings;
	if (!Character || !CS.ChargeVFX)
	{
		return;
	}

	USceneComponent* AttachTarget = Character->GetRootComponent();
	FName AttachSocketName = NAME_None;

	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	if (MeshComp && !CS.ChargeVFXSocketName.IsNone() && MeshComp->DoesSocketExist(CS.ChargeVFXSocketName))
	{
		AttachTarget = MeshComp;
		AttachSocketName = CS.ChargeVFXSocketName;
	}

	if (!AttachTarget)
	{
		return;
	}

	ActiveChargeVFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
		CS.ChargeVFX,
		AttachTarget,
		AttachSocketName,
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget,
		true,
		true,
		ENCPoolMethod::None
	);

	UpdateChargeVFX(0.f);
}

void UMA_CombatComponent::UpdateChargeVFX(const float ChargeRatio) const
{
	if (!ActiveChargeVFXComp)
	{
		return;
	}

	const FMAChargeSettings& CS = CurrentAttackStyle.ChargeSettings;
	const float StartScale = FMath::Max(0.f, CS.ChargeVFXMinScale);
	const float EndScale = FMath::Max(StartScale, CS.ChargeVFXMaxScale);
	const float Scale = FMath::Lerp(StartScale, EndScale, FMath::Clamp(ChargeRatio, 0.f, 1.f));
	ApplyChargeVFXScale(ActiveChargeVFXComp, Scale);
}

void UMA_CombatComponent::StopChargeVFX()
{
	UNiagaraComponent* ComponentToStop = ActiveChargeVFXComp.Get();
	ActiveChargeVFXComp = nullptr;

	if (!ComponentToStop)
	{
		return;
	}

	ComponentToStop->Deactivate();
}

void UMA_CombatComponent::ApplyOneShotPassiveProjectileModifiers(FMAProjectileInitParams& Params, int32& ProjectileCount, float& SpreadAngle)
{
	for (UMA_PassiveEffect* Effect : ActivePassiveEffects)
	{
		if (Effect)
		{
			Effect->ModifyProjectileOnFire(Params, ProjectileCount, SpreadAngle);
		}
	}
}

void UMA_CombatComponent::CollectPassiveProjectileVolleySlots(const FMAAdditionalProjectileFireContext& Context, TArray<FMAProjectileVolleySlot>& OutSlots, float& SpreadAngle)
{
	for (UMA_PassiveEffect* Effect : ActivePassiveEffects)
	{
		if (Effect)
		{
			Effect->CollectProjectileVolleySlots(Context, OutSlots, SpreadAngle);
		}
	}
}

void UMA_CombatComponent::NotifyPassiveProjectileFireCompleted(const FMAAdditionalProjectileFireContext& Context)
{
	for (UMA_PassiveEffect* Effect : ActivePassiveEffects)
	{
		if (Effect)
		{
			Effect->OnProjectileFireCompleted(Context);
		}
	}
}

bool UMA_CombatComponent::PlayAttackMontage(UAnimMontage* Montage) const
{
	if (!Montage || !PlayerState) return false;

	UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance) return false;

	const float AttackSpeed = PlayerState->GetFinalStats().AttackSpeed;
	const float SafeAttackSpeed = FMath::Max(AttackSpeed, KINDA_SMALL_NUMBER);
	const float Blend = 0.25f / SafeAttackSpeed;
	Montage->BlendOut.SetBlendTime(Blend);
	AnimInstance->Montage_Play(Montage, AttackSpeed);
	return true;
}

void UMA_CombatComponent::RefreshComponentTick()
{
	const bool bNeedsPassiveTick = ActivePassiveEffects.ContainsByPredicate(
		[](const TObjectPtr<UMA_PassiveEffect>& E) { return E && E->NeedsTick(); }
	);
	SetComponentTickEnabled(IsChargeMontageActive() || bNeedsPassiveTick);
}

bool UMA_CombatComponent::IsChargeMontageActive() const
{
	if (!Character || !ActiveChargeMontage) return false;
	const UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	return AnimInstance && AnimInstance->Montage_IsActive(ActiveChargeMontage);
}

// ─────────────────────────────────────────────────────────────
//  Fire
// ─────────────────────────────────────────────────────────────
