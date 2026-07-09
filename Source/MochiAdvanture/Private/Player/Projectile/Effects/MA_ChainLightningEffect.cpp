#include "Player/Projectile/Effects/MA_ChainLightningEffect.h"

#include "AI/MA_AICharacterBase.h"
#include "GameFramework/DamageType.h"
#include "Interface/MA_DamagableInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Player/DamageTypes/MA_LightningDamageType.h"
#include "Player/MA_CharacterBase.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Player/Projectile/MA_ProjectileBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "Utility/MA_CollisionChannels.h"

UMA_ChainLightningEffect::UMA_ChainLightningEffect()
{
	bCanTriggerOtherEffects = false;
	DamageTypeClass = UMA_LightningDamageType::StaticClass();
}

void UMA_ChainLightningEffect::OnProjectileHitWithContext(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context)
{
	OnProjectileHitWithSource(HitActor, Projectile, Location, Info, Context, FMAEffectCascadeSource::FromProjectile(Projectile));
}

void UMA_ChainLightningEffect::OnProjectileHitWithSource(AActor* HitActor, AMA_ProjectileBase* Projectile, FVector Location, const FMAProjectileEventInfo& Info, const FMAEffectCascadeContext& Context, const FMAEffectCascadeSource& Source)
{
	(void)Projectile;
	(void)Location;

	if (!HitActor || !Source.World)
	{
		return;
	}

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(MACollisionChannels::EnemyCharacter));

	// 타이머 간 공유되는 체인 실행 상태.
	// TSharedRef로 수명을 관리하며, 각 점프 결과가 다음 점프의 탐색 기준이 된다.
	struct FChainState
	{
		TWeakObjectPtr<AActor>              CurrentTarget;    // 다음 점프의 탐색 중심
		float                               CurrentDamage;
		TArray<TWeakObjectPtr<AActor>>      IgnoredActors;   // 소유자처럼 항상 무시할 액터
		TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
		TWeakObjectPtr<AController>         Controller;
		TWeakObjectPtr<AMA_ProjectileBase>  Projectile;
		TWeakObjectPtr<AActor>              Owner;
		TWeakObjectPtr<APawn>               Instigator;
		TWeakObjectPtr<AActor>              DamageCauser;
		TWeakObjectPtr<AActor>              SourceActor;
		TWeakObjectPtr<UMA_ChainLightningEffect> Effect;
		TWeakObjectPtr<UNiagaraSystem>      BeamVFX;
		FVector                             BeamVFXScale = FVector::OneVector;
		TArray<TObjectPtr<UMA_ProjectileEffect>> Effects;
		FName                               CollisionProfileName = FName(TEXT("PlayerProjectile"));
		FVector                             SourceForward = FVector::ForwardVector;
		TSubclassOf<UDamageType>            DamageTypeClass;
		float                               DamageTypeScaleMultiplier = 1.f;
		float                               EffectiveJumpRadius;
		float                               DamageDecayMultiplier;
		bool                                bCanTriggerOtherEffects = false;
		FMAEffectCascadeContext             Context;
		FMAProjectileEventInfo              EventInfo;
	};

	TSharedRef<FChainState> State = MakeShared<FChainState>();
	State->CurrentTarget   = HitActor;
	State->CurrentDamage   = ComputeInitialChainDamage(Info);
	State->ObjectTypes     = ObjectTypes;
	State->Controller      = Source.Controller;
	State->Projectile      = Source.Projectile;
	State->Owner           = Source.Owner;
	State->Instigator      = Source.Instigator;
	State->DamageCauser    = Source.DamageCauser;
	State->SourceActor     = Source.SourceActor;
	State->Effect          = this;
	State->BeamVFX         = BeamVFX.Get();
	State->BeamVFXScale    = BeamVFXScale;
	if (Source.Effects)
	{
		State->Effects = *Source.Effects;
	}
	State->CollisionProfileName = Source.CollisionProfileName;
	State->SourceForward   = Source.SourceForward;
	State->DamageTypeClass = ResolveDamageTypeClass();
	State->DamageTypeScaleMultiplier = GetDamageTypeScaleMultiplier(Source);
	State->EffectiveJumpRadius = ComputeEffectiveJumpRadius(Info);
	State->DamageDecayMultiplier = FMath::Clamp(DamageReceiveMultiplier, 0.f, 0.9f);
	State->bCanTriggerOtherEffects = CanTriggerOtherEffects();
	State->Context         = Context;
	State->EventInfo       = Info;

	if (AActor* Owner = Source.Owner)     State->IgnoredActors.AddUnique(Owner);
	if (APawn*  Instigator = Source.Instigator) State->IgnoredActors.AddUnique(Instigator);

	if (!MAEffectCascade::CanApplyAdditionalDamage(State->CurrentDamage * State->DamageTypeScaleMultiplier))
	{
		return;
	}

	// 한 번의 체인 점프를 수행하고, 남은 횟수가 있으면 0.1초 후에 자신을 복사해 다음 타이머를 건다.
	// - 타이머 발동 시점의 실제 위치를 사용하므로 이동한 타겟도 정확히 추적된다.
	// - 타겟이 이미 사망했다면 현재 탐색 중심에서 다른 살아있는 타겟을 재탐색한다.
	struct FChainStep
	{
		TSharedRef<FChainState> State;
		UWorld*                 World;

		void operator()() const
		{
			AActor* SearchCenter = State->CurrentTarget.Get();
			if (!SearchCenter) return;

			// IgnoredActors를 raw 포인터 배열로 변환 (소멸된 액터는 자동 제외)
			TArray<AActor*> RawIgnored;
			for (const TWeakObjectPtr<AActor>& W : State->IgnoredActors)
			{
				if (AActor* A = W.Get()) RawIgnored.Add(A);
			}
			RawIgnored.AddUnique(SearchCenter);

			// 탐색 중심 주변에서 후보 탐색
			TArray<AActor*> OverlapActors;
			UKismetSystemLibrary::SphereOverlapActors(
				World,
				SearchCenter->GetActorLocation(),
				State->EffectiveJumpRadius,
				State->ObjectTypes,
				nullptr,
				RawIgnored,
				OverlapActors
			);

			// 살아있는 후보 중 무작위 타겟 선택
			TArray<AActor*> ValidTargets;
			for (AActor* Actor : OverlapActors)
			{
				AMA_AICharacterBase* AICharacter = Cast<AMA_AICharacterBase>(Actor);
				if (!AICharacter || !AICharacter->Implements<UMA_DamagableInterface>()) continue;
				if (!IMA_DamagableInterface::Execute_IsAlive(AICharacter)) continue;
				ValidTargets.Add(Actor);
			}

			if (ValidTargets.IsEmpty()) return; // 주변에 살아있는 타겟 없음 → 체인 종료

			AActor* NextTarget = ValidTargets[FMath::RandRange(0, ValidTargets.Num() - 1)];

			// 데미지 적용 (위치는 발동 시점 기준)
			const float ScaledDamage = State->CurrentDamage * State->DamageTypeScaleMultiplier;
			if (!MAEffectCascade::CanApplyAdditionalDamage(ScaledDamage))
			{
				return;
			}

			const FVector ShotDir = (SearchCenter->GetActorLocation() - NextTarget->GetActorLocation()).GetSafeNormal();
			FHitResult HitResult;
			const float AppliedDamage = UGameplayStatics::ApplyPointDamage(
				NextTarget, ScaledDamage, ShotDir, HitResult,
				State->Controller.Get(), State->DamageCauser.IsValid() ? State->DamageCauser.Get() : State->SourceActor.Get(),
				State->DamageTypeClass
			);

			if (AppliedDamage > 0.f && !State->Effects.IsEmpty() && State->bCanTriggerOtherEffects)
			{
				FMAProjectileEventInfo ChainInfo = State->EventInfo;
				ChainInfo.Damage = AppliedDamage;

				FMAEffectCascadeSource ChainSource;
				ChainSource.World = World;
				ChainSource.Owner = State->Owner.Get();
				ChainSource.Instigator = State->Instigator.Get();
				ChainSource.Controller = State->Controller.Get();
				ChainSource.DamageCauser = State->DamageCauser.IsValid() ? State->DamageCauser.Get() : State->SourceActor.Get();
				ChainSource.SourceActor = State->SourceActor.Get();
				ChainSource.Projectile = State->Projectile.Get();
				ChainSource.Effects = &State->Effects;
				ChainSource.CollisionProfileName = State->CollisionProfileName;
				ChainSource.SourceForward = State->SourceForward;

				MAEffectCascade::DispatchHitEffects(State->Effects, NextTarget, NextTarget->GetActorLocation(), ChainInfo, State->Context, ChainSource);
			}

			// 빔 VFX
			if (AppliedDamage > 0.f)
			{
				if (const UMA_ChainLightningEffect* Effect = State->Effect.Get())
				{
					UNiagaraSystem* VFX = State->BeamVFX.Get();
					UNiagaraComponent* NiagaraComp = VFX ? UMA_EffectBase::SpawnScaleParameterizedSystemAtLocation(
							World,
							VFX,
							SearchCenter->GetActorLocation(),
							FRotator::ZeroRotator,
							UMA_ProjectileEffect::ApplyDamageVFXScale(
								State->BeamVFXScale,
								AppliedDamage,
								Effect->DamageVFXScaleSettings))
						: nullptr;
					if (NiagaraComp)
					{
						NiagaraComp->SetVectorParameter(FName("BeamEnd"), NextTarget->GetActorLocation());
					}
				}
			}

			// 상태 갱신: 다음 점프는 방금 맞힌 타겟을 기준으로 탐색
			State->CurrentTarget  = NextTarget;
			State->CurrentDamage *= State->DamageDecayMultiplier;

			// 데미지가 유효하면 0.1초 후 다음 점프 스케줄
			if (MAEffectCascade::CanApplyAdditionalDamage(State->CurrentDamage * State->DamageTypeScaleMultiplier))
			{
				FTimerHandle Handle;
				World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(*this), 0.1f, false);
			}
		}
	};

	FTimerHandle Handle;
	Source.World->GetTimerManager().SetTimer(
		Handle,
		FTimerDelegate::CreateLambda(FChainStep{ State, Source.World }),
		0.1f,
		false
	);
}

void UMA_ChainLightningEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	const UMA_ChainLightningEffect* ChainStack = Cast<UMA_ChainLightningEffect>(Stack);
	if (!ChainStack)
	{
		return;
	}

	BaseDamage += ChainStack->BaseDamage;
	DamageReceiveMultiplier = FMath::Clamp(DamageReceiveMultiplier + ChainStack->DamageReceiveMultiplier, 0.f, 0.9f);
	BaseJumpRadius += ChainStack->BaseJumpRadius;
	RangeReceiveMultiplier += ChainStack->RangeReceiveMultiplier;
	BeamVFXScale += ChainStack->BeamVFXScale;
	DamageVFXScaleSettings = ChainStack->DamageVFXScaleSettings;
	if (ChainStack->DamageTypeClass)
	{
		DamageTypeClass = ChainStack->DamageTypeClass;
	}
}

float UMA_ChainLightningEffect::ComputeInitialChainDamage(const FMAProjectileEventInfo& Info) const
{
	return BaseDamage + Info.Damage * DamageReceiveMultiplier;
}

float UMA_ChainLightningEffect::ComputeEffectiveJumpRadius(const FMAProjectileEventInfo& Info) const
{
	const float SourceRange = Info.Range > 0.f ? Info.Range : FallbackRange;
	return FMath::Max(0.f, BaseJumpRadius + FMath::Max(0.f, SourceRange) * RangeReceiveMultiplier);
}

TSubclassOf<UDamageType> UMA_ChainLightningEffect::ResolveDamageTypeClass() const
{
	return DamageTypeClass ? DamageTypeClass : TSubclassOf<UDamageType>(UMA_LightningDamageType::StaticClass());
}

float UMA_ChainLightningEffect::GetDamageTypeScaleMultiplier(const FMAEffectCascadeSource& Source) const
{
	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(Source.Instigator);
	if (!Character)
	{
		Character = Cast<AMA_CharacterBase>(Source.Owner);
	}

	const AMA_PlayerStateBase* PlayerState = Character ? Character->GetMAPlayerState() : nullptr;
	return PlayerState ? PlayerState->GetDamageTypeScaleMultiplier(ResolveDamageTypeClass()) : 1.f;
}
