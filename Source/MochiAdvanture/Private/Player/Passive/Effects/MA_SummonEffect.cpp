#include "Player/Passive/Effects/MA_SummonEffect.h"

#include "Player/MA_CharacterBase.h"

// ─────────────────────────────────────────────────────────────
//  Lifecycle
// ─────────────────────────────────────────────────────────────

void UMA_SummonEffect::OnActivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnActivated_Implementation(Character);
	if (!Character)
	{
		return;
	}

	// 인스턴스 준비 단계 — 실제 소환은 AddStack(Modifier)에서 수행.
	CachedCharacter = Character;
}

void UMA_SummonEffect::OnDeactivated_Implementation(AMA_CharacterBase* Character)
{
	Super::OnDeactivated_Implementation(Character);
	for (AMA_MinionBase* Minion : SpawnedMinions)
	{
		if (IsValid(Minion))
		{
			Minion->Destroy();
		}
	}
	SpawnedMinions.Empty();

	CachedCharacter = nullptr;
}

void UMA_SummonEffect::AddStack_Implementation(const UMA_EffectBase* Stack)
{
	Super::AddStack_Implementation(Stack);
	// 같은 소환수는 중첩 없이 1기만 유지.
	if (SpawnedMinions.Num() > 0)
	{
		return;
	}

	SpawnMinion();
}

// ─────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────

void UMA_SummonEffect::SpawnMinion()
{
	if (!CachedCharacter || !MinionClass)
	{
		return;
	}

	// 플레이어 위치에서 스폰 — 포메이션 위치는 CombatComponent.RegisterMinion에서 배정
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner      = CachedCharacter;
	SpawnParams.Instigator = CachedCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMA_MinionBase* Minion = CachedCharacter->GetWorld()->SpawnActor<AMA_MinionBase>(
		MinionClass,
		FTransform(CachedCharacter->GetActorRotation(), CachedCharacter->GetActorLocation()),
		SpawnParams
	);

	if (!Minion)
	{
		return;
	}

	Minion->InitializeMinion(CachedCharacter);
	SpawnedMinions.Add(Minion);
}
