// Fill out your copyright notice in the Description page of Project Settings.


#include "Room/MA_RoomPoolData.h"

#include "AI/MA_AICharacterBase.h"
#include "Contents/MA_BaseNPC.h"

#if WITH_EDITOR
template <typename T>
static FString GetActorClassDisplayName(const TSubclassOf<T>& ActorClass)
{
	if (!ActorClass)
	{
		return TEXT("None");
	}

	FString ClassName = ActorClass->GetName();
	ClassName.RemoveFromEnd(TEXT("_C"));
	return ClassName;
}

static void RefreshRoomDisplayTitles(TArray<FRoomDefinition>& Rooms)
{
	for (FRoomDefinition& Room : Rooms)
	{
		// Deprecated: Room environment selection is disabled. Display titles no longer include Interior/Exterior.
		// const FString EnvStr = UEnum::GetValueAsString(Room.MapEnvironment).Replace(TEXT("EMapEnvironment::"), TEXT(""));
		Room.DisplayTitle = FString::Printf(TEXT("%s  [%d ~ %d]"), *Room.RoomID.ToString(), Room.MinDepth, Room.MaxDepth);

		for (FWaveDefinition& Wave : Room.Waves)
		{
			for (FEnemySpawnEntry& Enemy : Wave.Enemies)
			{
				Enemy.DisplayTitle = GetActorClassDisplayName(Enemy.EnemyClass);
			}
		}

		for (FNPCSpawnEntry& NPC : Room.NPCSpawns)
		{
			NPC.DisplayTitle = FString::Printf(
				TEXT("%s / %s"),
				*GetActorClassDisplayName(NPC.NPCClass),
				*NPC.SpawnPointTag.ToString());
		}
	}
}

void UMA_RoomPoolData::SortByDepth()
{
	Rooms.StableSort([](const FRoomDefinition& A, const FRoomDefinition& B)
	{
		if (A.MinDepth != B.MinDepth)
		{
			return A.MinDepth < B.MinDepth;
		}
		return A.MaxDepth < B.MaxDepth;
	});

	RefreshRoomDisplayTitles(Rooms);
	(void)MarkPackageDirty();
}

void UMA_RoomPoolData::SortByRoomID()
{
	Rooms.StableSort([](const FRoomDefinition& A, const FRoomDefinition& B)
	{
		return A.RoomID.ToString() < B.RoomID.ToString();
	});

	RefreshRoomDisplayTitles(Rooms);
	(void)MarkPackageDirty();
}

void UMA_RoomPoolData::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	RefreshRoomDisplayTitles(Rooms);
}

void UMA_RoomPoolData::PostLoad()
{
	Super::PostLoad();
	RefreshRoomDisplayTitles(Rooms);
}
#endif
