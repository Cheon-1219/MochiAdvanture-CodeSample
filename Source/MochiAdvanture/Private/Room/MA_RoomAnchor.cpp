#include "Room/MA_RoomAnchor.h"

#include "Algo/RandomShuffle.h"
#include "Components/ArrowComponent.h"
#include "Room/MA_EnemySpawnArea.h"
#include "Room/MA_RoomChoicePortal.h"

AMA_RoomAnchor::AMA_RoomAnchor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComp = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootComp);

}

// ─────────────────────────────────────────────────────────────
//  Entry Points
// ─────────────────────────────────────────────────────────────

FTransform AMA_RoomAnchor::GetEntryTransform() const
{
	if (IsValid(EntryPoint))
	{
		return EntryPoint->GetComponentTransform();
	}

	return GetActorTransform();
}

// ─────────────────────────────────────────────────────────────
//  Enemy Spawn Areas
// ─────────────────────────────────────────────────────────────

FTransform AMA_RoomAnchor::GetRandomEnemySpawnTransform(
	const AActor* AvoidActor,
	float MinDistanceFromAvoidActor,
	float MaxDistanceFromAvoidActor) const
{
	TArray<AMA_EnemySpawnArea*> SpawnAreas;
	SpawnAreas.Reserve(EnemySpawnAreas.Num());

	for (AMA_EnemySpawnArea* Area : EnemySpawnAreas)
	{
		if (IsValid(Area))
		{
			SpawnAreas.AddUnique(Area);
		}
	}

	if (SpawnAreas.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[RoomAnchor] GetRandomEnemySpawnTransform: EnemySpawnAreas가 설정되지 않았습니다 (%s). Anchor 중심에 스폰합니다."),
			*GetName());
		return GetActorTransform();
	}

	if (SpawnAreas.Num() > 1)
	{
		Algo::RandomShuffle(SpawnAreas);
	}

	for (AMA_EnemySpawnArea* Area : SpawnAreas)
	{
		FTransform SpawnTransform;
		if (Area->GetRandomSpawnTransform(
			SpawnTransform,
			AvoidActor,
			MinDistanceFromAvoidActor,
			MaxDistanceFromAvoidActor))
		{
			return SpawnTransform;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[RoomAnchor] GetRandomEnemySpawnTransform: %d개의 EnemySpawnArea에서 유효 위치를 찾지 못했습니다 (%s). Anchor 중심에 스폰합니다."),
		SpawnAreas.Num(), *GetName());
	return GetActorTransform();
}

// ─────────────────────────────────────────────────────────────
//  NPC Spawn Points
// ─────────────────────────────────────────────────────────────

FTransform AMA_RoomAnchor::GetNPCSpawnTransformByTag(FName SpawnTag) const
{
	UE_LOG(LogTemp, Log, TEXT("[RoomAnchor][NPCSpawn] Anchor=%s | RequestedTag='%s' | RegisteredPoints=%d"),
		*GetName(), *SpawnTag.ToString(), NPCSpawnPoints.Num());

	for (int32 Index = 0; Index < NPCSpawnPoints.Num(); ++Index)
	{
		const FNPCSpawnPoint& SpawnPoint = NPCSpawnPoints[Index];
		const bool bArrowValid = IsValid(SpawnPoint.Arrow);
		const FString ArrowLocation = bArrowValid
			? SpawnPoint.Arrow->GetComponentLocation().ToString()
			: FString(TEXT("Invalid"));

		UE_LOG(LogTemp, Log, TEXT("[RoomAnchor][NPCSpawn] Point[%d] Tag='%s' | ArrowValid=%s | Location=%s"),
			Index,
			*SpawnPoint.SpawnTag.ToString(),
			bArrowValid ? TEXT("true") : TEXT("false"),
			*ArrowLocation);
	}

	if (!SpawnTag.IsNone())
	{
		for (const FNPCSpawnPoint& SpawnPoint : NPCSpawnPoints)
		{
			if (SpawnPoint.SpawnTag == SpawnTag && IsValid(SpawnPoint.Arrow))
			{
				const FTransform MatchedTransform = SpawnPoint.Arrow->GetComponentTransform();
				UE_LOG(LogTemp, Log, TEXT("[RoomAnchor][NPCSpawn] Matched Tag='%s' | Location=%s | Rotation=%s"),
					*SpawnTag.ToString(),
					*MatchedTransform.GetLocation().ToString(),
					*MatchedTransform.GetRotation().Rotator().ToString());
				return MatchedTransform;
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("[RoomAnchor] GetNPCSpawnTransformByTag: 태그 '%s'에 해당하는 SpawnPoint를 찾을 수 없습니다 (%s). Anchor 중심에 스폰합니다."),
			*SpawnTag.ToString(), *GetName());
	}

	UE_LOG(LogTemp, Warning, TEXT("[RoomAnchor][NPCSpawn] FallbackToAnchor | RequestedTag='%s' | AnchorLocation=%s | AnchorRotation=%s"),
		*SpawnTag.ToString(),
		*GetActorLocation().ToString(),
		*GetActorRotation().ToString());
	return GetActorTransform();
}

TArray<AMA_RoomChoicePortal*> AMA_RoomAnchor::GetExitChoicePortalsOrdered() const
{
	TArray<AMA_RoomChoicePortal*> Result;
	Result.Reserve(ExitChoicePortals.Num());

	for (AMA_RoomChoicePortal* Portal : ExitChoicePortals)
	{
		if (IsValid(Portal))
		{
			Result.Add(Portal);
		}
	}

	return Result;
}
