#include "Run/MA_RunMapGenerator.h"

#include "Run/MA_RunMapGenerationData.h"

namespace
{
ERunPhase ResolvePhaseFromDepthForMap(int32 Depth)
{
	if (Depth <= 9)  return ERunPhase::First;
	if (Depth <= 19) return ERunPhase::Second;
	if (Depth <= 29) return ERunPhase::Third;
	return ERunPhase::Fourth;
}

FMA_RunMapNode* FindNodeByID(FMA_RunMapData& MapData, int32 NodeID)
{
	return MapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}

const FMA_RunMapNode* FindNodeByID(const FMA_RunMapData& MapData, int32 NodeID)
{
	return MapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}

void AddUniqueLink(FMA_RunMapData& MapData, int32 FromNodeID, int32 ToNodeID)
{
	FMA_RunMapNode* FromNode = FindNodeByID(MapData, FromNodeID);
	FMA_RunMapNode* ToNode = FindNodeByID(MapData, ToNodeID);
	if (!FromNode || !ToNode)
	{
		return;
	}

	FromNode->ConnectedNodeIDs.AddUnique(ToNodeID);
	ToNode->IncomingNodeIDs.AddUnique(FromNodeID);
}

bool LinksCross(const FMA_RunMapNode& AFrom, const FMA_RunMapNode& ATo, const FMA_RunMapNode& BFrom, const FMA_RunMapNode& BTo)
{
	if (AFrom.FloorIndex != BFrom.FloorIndex || ATo.FloorIndex != BTo.FloorIndex)
	{
		return false;
	}
	return (AFrom.Position2D.X < BFrom.Position2D.X && ATo.Position2D.X > BTo.Position2D.X)
		|| (AFrom.Position2D.X > BFrom.Position2D.X && ATo.Position2D.X < BTo.Position2D.X);
}

bool WouldLinkCrossExisting(const FMA_RunMapData& MapData, int32 FromNodeID, int32 ToNodeID)
{
	const FMA_RunMapNode* NewFrom = FindNodeByID(MapData, FromNodeID);
	const FMA_RunMapNode* NewTo = FindNodeByID(MapData, ToNodeID);
	if (!NewFrom || !NewTo)
	{
		return true;
	}

	for (const FMA_RunMapNode& ExistingFrom : MapData.Nodes)
	{
		if (ExistingFrom.FloorIndex != NewFrom->FloorIndex)
		{
			continue;
		}

		for (int32 ExistingToID : ExistingFrom.ConnectedNodeIDs)
		{
			if (ExistingFrom.NodeID == FromNodeID && ExistingToID == ToNodeID)
			{
				continue;
			}

			const FMA_RunMapNode* ExistingTo = FindNodeByID(MapData, ExistingToID);
			if (!ExistingTo)
			{
				continue;
			}

			if (LinksCross(*NewFrom, *NewTo, ExistingFrom, *ExistingTo))
			{
				return true;
			}
		}
	}

	return false;
}

bool AddLinkIfNonCrossing(FMA_RunMapData& MapData, int32 FromNodeID, int32 ToNodeID)
{
	if (WouldLinkCrossExisting(MapData, FromNodeID, ToNodeID))
	{
		return false;
	}

	AddUniqueLink(MapData, FromNodeID, ToNodeID);
	return true;
}

TArray<int32> GetNodeIDsOnFloor(const FMA_RunMapData& MapData, int32 FloorIndex)
{
	TArray<int32> Result;
	for (const FMA_RunMapNode& Node : MapData.Nodes)
	{
		if (Node.FloorIndex == FloorIndex)
		{
			Result.Add(Node.NodeID);
		}
	}
	Result.Sort([&MapData](int32 A, int32 B)
	{
		const FMA_RunMapNode* NodeA = FindNodeByID(MapData, A);
		const FMA_RunMapNode* NodeB = FindNodeByID(MapData, B);
		return NodeA && NodeB ? NodeA->Position2D.X < NodeB->Position2D.X : A < B;
	});
	return Result;
}

int32 CountLinkCrossings(const FMA_RunMapData& MapData)
{
	struct FLink
	{
		const FMA_RunMapNode* From = nullptr;
		const FMA_RunMapNode* To = nullptr;
	};

	TArray<FLink> Links;
	for (const FMA_RunMapNode& FromNode : MapData.Nodes)
	{
		for (int32 ToID : FromNode.ConnectedNodeIDs)
		{
			if (const FMA_RunMapNode* ToNode = FindNodeByID(MapData, ToID))
			{
				Links.Add({ &FromNode, ToNode });
			}
		}
	}

	int32 Crossings = 0;
	for (int32 i = 0; i < Links.Num(); ++i)
	{
		for (int32 j = i + 1; j < Links.Num(); ++j)
		{
			if (Links[i].From && Links[i].To && Links[j].From && Links[j].To
				&& LinksCross(*Links[i].From, *Links[i].To, *Links[j].From, *Links[j].To))
			{
				++Crossings;
			}
		}
	}
	return Crossings;
}

bool ValidateReachability(const FMA_RunMapData& MapData, int32 TotalFloors)
{
	TSet<int32> ReachableFromStart;
	TArray<int32> Stack = GetNodeIDsOnFloor(MapData, 0);
	for (int32 StartID : Stack)
	{
		ReachableFromStart.Add(StartID);
	}

	while (!Stack.IsEmpty())
	{
		const int32 NodeID = Stack.Pop();
		const FMA_RunMapNode* Node = FindNodeByID(MapData, NodeID);
		if (!Node)
		{
			continue;
		}

		for (int32 NextID : Node->ConnectedNodeIDs)
		{
			if (!ReachableFromStart.Contains(NextID))
			{
				ReachableFromStart.Add(NextID);
				Stack.Add(NextID);
			}
		}
	}

	TSet<int32> CanReachBoss;
	Stack.Reset();
	if (MapData.BossNodeID != INDEX_NONE)
	{
		Stack.Add(MapData.BossNodeID);
		CanReachBoss.Add(MapData.BossNodeID);
	}

	while (!Stack.IsEmpty())
	{
		const int32 NodeID = Stack.Pop();
		const FMA_RunMapNode* Node = FindNodeByID(MapData, NodeID);
		if (!Node)
		{
			continue;
		}

		for (int32 PrevID : Node->IncomingNodeIDs)
		{
			if (!CanReachBoss.Contains(PrevID))
			{
				CanReachBoss.Add(PrevID);
				Stack.Add(PrevID);
			}
		}
	}

	for (const FMA_RunMapNode& Node : MapData.Nodes)
	{
		if (!ReachableFromStart.Contains(Node.NodeID) || !CanReachBoss.Contains(Node.NodeID))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] 도달성 검증 실패 | NodeID=%d | Floor=%d | Column=%d | FromStart=%s | ToBoss=%s | Incoming=%d | Outgoing=%d"),
				Node.NodeID,
				Node.FloorIndex,
				Node.ColumnIndex,
				ReachableFromStart.Contains(Node.NodeID) ? TEXT("true") : TEXT("false"),
				CanReachBoss.Contains(Node.NodeID) ? TEXT("true") : TEXT("false"),
				Node.IncomingNodeIDs.Num(),
				Node.ConnectedNodeIDs.Num());
			return false;
		}
		if (Node.FloorIndex > 0 && Node.IncomingNodeIDs.IsEmpty())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] Incoming 없는 노드 | NodeID=%d | Floor=%d | Column=%d"),
				Node.NodeID,
				Node.FloorIndex,
				Node.ColumnIndex);
			return false;
		}
		if (Node.FloorIndex < TotalFloors - 1 && Node.ConnectedNodeIDs.IsEmpty())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] Outgoing 없는 노드 | NodeID=%d | Floor=%d | Column=%d"),
				Node.NodeID,
				Node.FloorIndex,
				Node.ColumnIndex);
			return false;
		}
	}

	return true;
}

ERoomType PickWeightedRoomType(const FMA_RunMapFloorRule& Rule, FRandomStream& RandomStream)
{
	if (Rule.bUseFixedRoomType)
	{
		return Rule.FixedRoomType;
	}

	float TotalWeight = 0.f;
	for (const FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
	{
		if (Entry.RoomType != ERoomType::Error)
		{
			TotalWeight += FMath::Max(0.f, Entry.Weight);
		}
	}

	if (TotalWeight <= 0.f)
	{
		return ERoomType::Combat;
	}

	float Roll = RandomStream.FRandRange(0.f, TotalWeight);
	for (const FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
	{
		if (Entry.RoomType == ERoomType::Error)
		{
			continue;
		}

		Roll -= FMath::Max(0.f, Entry.Weight);
		if (Roll <= 0.f)
		{
			return Entry.RoomType;
		}
	}

	return Rule.RoomTypeWeights.Last().RoomType;
}

float GetBaseWeightForRoomType(const FMA_RunMapFloorRule& Rule, ERoomType RoomType)
{
	if (Rule.bUseFixedRoomType)
	{
		return Rule.FixedRoomType == RoomType ? 1.0f : 0.0f;
	}

	float Weight = 0.f;
	for (const FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
	{
		if (Entry.RoomType == RoomType)
		{
			Weight += FMath::Max(0.f, Entry.Weight);
		}
	}
	return Weight;
}

FMA_RunMapRoomTypeDistributionRule MakeFallbackDistributionRule(
	ERoomType RoomType,
	int32 SoftMinCount,
	int32 SoftMaxCount,
	float UnderMinBoost,
	float OverMaxMultiplier,
	float SameFloorMultiplier,
	int32 NearbyFloorRadius,
	float NearbyFloorMultiplier,
	float IncomingRepeatMultiplier,
	int32 StarvationFloorGap,
	float StarvationBoost,
	bool bExcludePreBossFloorFromQuota)
{
	FMA_RunMapRoomTypeDistributionRule Rule;
	Rule.RoomType = RoomType;
	Rule.SoftMinCount = SoftMinCount;
	Rule.SoftMaxCount = SoftMaxCount;
	Rule.UnderMinBoost = UnderMinBoost;
	Rule.OverMaxMultiplier = OverMaxMultiplier;
	Rule.SameFloorMultiplier = SameFloorMultiplier;
	Rule.NearbyFloorRadius = NearbyFloorRadius;
	Rule.NearbyFloorMultiplier = NearbyFloorMultiplier;
	Rule.IncomingRepeatMultiplier = IncomingRepeatMultiplier;
	Rule.StarvationFloorGap = StarvationFloorGap;
	Rule.StarvationBoost = StarvationBoost;
	Rule.bExcludePreBossFloorFromQuota = bExcludePreBossFloorFromQuota;
	return Rule;
}

const TArray<FMA_RunMapRoomTypeDistributionRule>& GetFallbackDistributionRules()
{
	static TArray<FMA_RunMapRoomTypeDistributionRule> FallbackRules;
	if (FallbackRules.IsEmpty())
	{
		FallbackRules.Add(MakeFallbackDistributionRule(ERoomType::Shop, 2, 4, 4.0f, 0.05f, 0.05f, 2, 0.35f, 0.35f, 4, 1.8f, false));
		FallbackRules.Add(MakeFallbackDistributionRule(ERoomType::Rest, 2, 4, 4.0f, 0.05f, 0.05f, 2, 0.35f, 0.35f, 4, 1.8f, true));
		FallbackRules.Add(MakeFallbackDistributionRule(ERoomType::Elite, 4, 6, 3.0f, 0.15f, 0.20f, 1, 0.55f, 0.35f, 3, 1.5f, false));
	}
	return FallbackRules;
}

const FMA_RunMapRoomTypeDistributionRule* FindDistributionRule(
	const UMA_RunMapGenerationData* Config,
	ERoomType RoomType)
{
	if (!IsValid(Config))
	{
		return nullptr;
	}

	const TArray<FMA_RunMapRoomTypeDistributionRule>& Rules = Config->RoomTypeDistributionRules.IsEmpty()
		? GetFallbackDistributionRules()
		: Config->RoomTypeDistributionRules;
	return Rules.FindByPredicate([RoomType](const FMA_RunMapRoomTypeDistributionRule& Rule)
	{
		return Rule.RoomType == RoomType;
	});
}

bool ShouldCountRoomTypeForDistribution(
	const UMA_RunMapGenerationData* Config,
	const FMA_RunMapRoomTypeDistributionRule& Rule,
	int32 FloorIndex)
{
	return !(Rule.bExcludePreBossFloorFromQuota && IsValid(Config) && FloorIndex == Config->TotalFloors - 2);
}

bool IsRoomAllowedForNode(
	const FRoomDefinition& Room,
	ERoomType RoomType,
	int32 AbsoluteDepth,
	const TSet<FName>& UsedUniqueRoomIDs,
	const TSet<FName>& ExcludedLevelNames)
{
	const FName LevelName = Room.GetLevelName();
	if (Room.RoomID.IsNone() || LevelName.IsNone())
	{
		return false;
	}
	if (ExcludedLevelNames.Contains(LevelName))
	{
		return false;
	}
	if (Room.RoomType != RoomType)
	{
		return false;
	}
	if (AbsoluteDepth < Room.MinDepth || AbsoluteDepth > Room.MaxDepth)
	{
		return false;
	}
	const ERunPhase Phase = ResolvePhaseFromDepthForMap(AbsoluteDepth);
	if (!Room.AllowedPhase.IsEmpty() && !Room.AllowedPhase.Contains(Phase))
	{
		return false;
	}
	if (Room.bUnique && UsedUniqueRoomIDs.Contains(Room.RoomID))
	{
		return false;
	}
	return true;
}

bool HasRoomCandidateForNode(
	const UMA_RoomPoolData* RoomPool,
	ERoomType RoomType,
	int32 AbsoluteDepth,
	const TSet<FName>& UsedUniqueRoomIDs,
	const TSet<FName>& ExcludedLevelNames)
{
	if (!IsValid(RoomPool))
	{
		return false;
	}

	for (const FRoomDefinition& Room : RoomPool->Rooms)
	{
		if (IsRoomAllowedForNode(Room, RoomType, AbsoluteDepth, UsedUniqueRoomIDs, ExcludedLevelNames)
			&& Room.Weight > 0.f)
		{
			return true;
		}
	}

	return false;
}

bool IsAdjustableRoomTypeFloor(const UMA_RunMapGenerationData* Config, int32 FloorIndex)
{
	if (!IsValid(Config) || FloorIndex <= 0 || FloorIndex >= Config->TotalFloors - 1)
	{
		return false;
	}

	const FMA_RunMapFloorRule* Rule = Config->FindRuleForFloor(FloorIndex);
	return Rule && !Rule->bUseFixedRoomType;
}

int32 CountRemainingEligibleSlotsForRoomType(
	const FMA_RunMapData& MapData,
	const UMA_RunMapGenerationData* Config,
	const FMA_RunMapRoomTypeDistributionRule& DistributionRule,
	int32 CurrentNodeIndex)
{
	int32 Result = 0;
	for (int32 NodeIndex = CurrentNodeIndex; NodeIndex < MapData.Nodes.Num(); ++NodeIndex)
	{
		const FMA_RunMapNode& Node = MapData.Nodes[NodeIndex];
		if (!IsAdjustableRoomTypeFloor(Config, Node.FloorIndex)
			|| !ShouldCountRoomTypeForDistribution(Config, DistributionRule, Node.FloorIndex))
		{
			continue;
		}

		const FMA_RunMapFloorRule* Rule = Config->FindRuleForFloor(Node.FloorIndex);
		if (Rule && GetBaseWeightForRoomType(*Rule, DistributionRule.RoomType) > 0.f)
		{
			++Result;
		}
	}
	return Result;
}

int32 GetAssignedCountOnFloor(
	const TMap<int32, TMap<ERoomType, int32>>& AssignedCountsByFloor,
	int32 FloorIndex,
	ERoomType RoomType)
{
	if (const TMap<ERoomType, int32>* FloorCounts = AssignedCountsByFloor.Find(FloorIndex))
	{
		return FloorCounts->FindRef(RoomType);
	}
	return 0;
}

float ComputeAdjustedRoomTypeWeight(
	const FMA_RunMapData& MapData,
	const UMA_RunMapGenerationData* Config,
	const UMA_RoomPoolData* RoomPool,
	const FMA_RunMapNode& Node,
	int32 NodeIndex,
	ERoomType RoomType,
	float BaseWeight,
	const TSet<FName>& UsedUniqueRoomIDs,
	const TSet<FName>& ExcludedLevelNames,
	const TMap<ERoomType, int32>& CountedRoomTypeCounts,
	const TMap<int32, TMap<ERoomType, int32>>& AssignedCountsByFloor,
	const TMap<int32, ERoomType>& AssignedRoomTypesByNodeID,
	const TMap<ERoomType, int32>& LastAssignedFloorByRoomType)
{
	if (BaseWeight <= 0.f || RoomType == ERoomType::Error
		|| !HasRoomCandidateForNode(RoomPool, RoomType, Node.AbsoluteDepth, UsedUniqueRoomIDs, ExcludedLevelNames))
	{
		return 0.f;
	}

	const FMA_RunMapRoomTypeDistributionRule* DistributionRule = FindDistributionRule(Config, RoomType);
	if (!DistributionRule)
	{
		return BaseWeight;
	}

	float Weight = BaseWeight;
	const int32 CurrentCount = CountedRoomTypeCounts.FindRef(RoomType);
	if (DistributionRule->SoftMaxCount > 0 && CurrentCount >= DistributionRule->SoftMaxCount)
	{
		Weight *= FMath::Max(0.f, DistributionRule->OverMaxMultiplier);
	}

	if (DistributionRule->SoftMinCount > 0 && CurrentCount < DistributionRule->SoftMinCount)
	{
		const int32 MissingCount = DistributionRule->SoftMinCount - CurrentCount;
		const int32 RemainingEligibleSlots = CountRemainingEligibleSlotsForRoomType(MapData, Config, *DistributionRule, NodeIndex);
		const float Urgency = RemainingEligibleSlots > 0
			? FMath::Clamp(static_cast<float>(MissingCount * 2) / static_cast<float>(RemainingEligibleSlots), 0.5f, 3.0f)
			: 3.0f;
		Weight *= 1.0f + (FMath::Max(1.0f, DistributionRule->UnderMinBoost) - 1.0f) * Urgency;
	}

	if (GetAssignedCountOnFloor(AssignedCountsByFloor, Node.FloorIndex, RoomType) > 0)
	{
		Weight *= FMath::Max(0.f, DistributionRule->SameFloorMultiplier);
	}

	if (DistributionRule->NearbyFloorRadius > 0)
	{
		bool bFoundNearbyFloor = false;
		for (int32 FloorIndex = FMath::Max(0, Node.FloorIndex - DistributionRule->NearbyFloorRadius);
			FloorIndex < Node.FloorIndex;
			++FloorIndex)
		{
			if (GetAssignedCountOnFloor(AssignedCountsByFloor, FloorIndex, RoomType) > 0)
			{
				bFoundNearbyFloor = true;
				break;
			}
		}

		if (bFoundNearbyFloor)
		{
			Weight *= FMath::Max(0.f, DistributionRule->NearbyFloorMultiplier);
		}
	}

	for (int32 IncomingNodeID : Node.IncomingNodeIDs)
	{
		if (const ERoomType* IncomingRoomType = AssignedRoomTypesByNodeID.Find(IncomingNodeID))
		{
			if (*IncomingRoomType == RoomType)
			{
				Weight *= FMath::Max(0.f, DistributionRule->IncomingRepeatMultiplier);
				break;
			}
		}
	}

	if (DistributionRule->StarvationFloorGap > 0)
	{
		const int32 LastAssignedFloor = LastAssignedFloorByRoomType.FindRef(RoomType);
		const int32 FloorGap = LastAssignedFloor > 0 ? Node.FloorIndex - LastAssignedFloor : Node.FloorIndex;
		if (FloorGap >= DistributionRule->StarvationFloorGap)
		{
			Weight *= FMath::Max(1.0f, DistributionRule->StarvationBoost);
		}
	}

	return FMath::Max(0.f, Weight);
}

ERoomType PickAdjustedRoomType(
	const FMA_RunMapData& MapData,
	const UMA_RunMapGenerationData* Config,
	const UMA_RoomPoolData* RoomPool,
	const FMA_RunMapFloorRule& Rule,
	const FMA_RunMapNode& Node,
	int32 NodeIndex,
	const TSet<FName>& UsedUniqueRoomIDs,
	const TSet<FName>& ExcludedLevelNames,
	const TMap<ERoomType, int32>& CountedRoomTypeCounts,
	const TMap<int32, TMap<ERoomType, int32>>& AssignedCountsByFloor,
	const TMap<int32, ERoomType>& AssignedRoomTypesByNodeID,
	const TMap<ERoomType, int32>& LastAssignedFloorByRoomType,
	FRandomStream& RandomStream)
{
	struct FWeightedRoomType
	{
		ERoomType RoomType = ERoomType::Error;
		float Weight = 0.f;
	};

	TArray<FWeightedRoomType> WeightedRoomTypes;
	float TotalWeight = 0.f;
	for (const FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
	{
		const float AdjustedWeight = ComputeAdjustedRoomTypeWeight(
			MapData,
			Config,
			RoomPool,
			Node,
			NodeIndex,
			Entry.RoomType,
			FMath::Max(0.f, Entry.Weight),
			UsedUniqueRoomIDs,
			ExcludedLevelNames,
			CountedRoomTypeCounts,
			AssignedCountsByFloor,
			AssignedRoomTypesByNodeID,
			LastAssignedFloorByRoomType);
		if (AdjustedWeight > 0.f)
		{
			WeightedRoomTypes.Add({ Entry.RoomType, AdjustedWeight });
			TotalWeight += AdjustedWeight;
		}
	}

	if (TotalWeight <= 0.f)
	{
		for (const FMA_RunMapRoomTypeWeight& Entry : Rule.RoomTypeWeights)
		{
			const float BaseWeight = FMath::Max(0.f, Entry.Weight);
			if (BaseWeight > 0.f && Entry.RoomType != ERoomType::Error
				&& HasRoomCandidateForNode(RoomPool, Entry.RoomType, Node.AbsoluteDepth, UsedUniqueRoomIDs, ExcludedLevelNames))
			{
				WeightedRoomTypes.Add({ Entry.RoomType, BaseWeight });
				TotalWeight += BaseWeight;
			}
		}
	}

	if (TotalWeight <= 0.f)
	{
		return PickWeightedRoomType(Rule, RandomStream);
	}

	float Roll = RandomStream.FRandRange(0.f, TotalWeight);
	for (const FWeightedRoomType& Entry : WeightedRoomTypes)
	{
		Roll -= Entry.Weight;
		if (Roll <= 0.f)
		{
			return Entry.RoomType;
		}
	}

	return WeightedRoomTypes.Last().RoomType;
}

bool PickRoomForNode(
	const UMA_RoomPoolData* RoomPool,
	ERoomType RoomType,
	int32 AbsoluteDepth,
	const TSet<FName>& UsedUniqueRoomIDs,
	const TSet<FName>& ExcludedLevelNames,
	FRandomStream& RandomStream,
	FRoomDefinition& OutRoom)
{
	if (!IsValid(RoomPool))
	{
		return false;
	}

	TArray<FRoomDefinition> Candidates;
	int32 TypeMatchCount = 0;
	int32 ValidLevelCount = 0;
	int32 DepthAllowedCount = 0;
	int32 PhaseAllowedCount = 0;
	int32 UniqueAllowedCount = 0;
	int32 NonRepeatedLevelCount = 0;
	for (const FRoomDefinition& Room : RoomPool->Rooms)
	{
		const FName LevelName = Room.GetLevelName();
		if (Room.RoomType == RoomType)
		{
			++TypeMatchCount;
			if (!Room.RoomID.IsNone() && !LevelName.IsNone())
			{
				++ValidLevelCount;
				if (AbsoluteDepth >= Room.MinDepth && AbsoluteDepth <= Room.MaxDepth)
				{
					++DepthAllowedCount;
					const ERunPhase Phase = ResolvePhaseFromDepthForMap(AbsoluteDepth);
					if (Room.AllowedPhase.IsEmpty() || Room.AllowedPhase.Contains(Phase))
					{
						++PhaseAllowedCount;
						if (!Room.bUnique || !UsedUniqueRoomIDs.Contains(Room.RoomID))
						{
							++UniqueAllowedCount;
							if (!ExcludedLevelNames.Contains(LevelName))
							{
								++NonRepeatedLevelCount;
							}
						}
					}
				}
			}
		}

		if (IsRoomAllowedForNode(Room, RoomType, AbsoluteDepth, UsedUniqueRoomIDs, ExcludedLevelNames))
		{
			Candidates.Add(Room);
		}
	}

	float TotalWeight = 0.f;
	for (const FRoomDefinition& Candidate : Candidates)
	{
		TotalWeight += FMath::Max(0.f, Candidate.Weight);
	}
	if (TotalWeight <= 0.f)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[RunMapGenerator] 방 후보 없음 또는 Weight 0 | Type=%s | Depth=%d | TypeMatches=%d | ValidLevel=%d | DepthAllowed=%d | PhaseAllowed=%d | UniqueAllowed=%d | NonRepeatedLevel=%d | ExcludedLevels=%d | Candidates=%d | TotalWeight=%.2f"),
			*UEnum::GetValueAsString(RoomType),
			AbsoluteDepth,
			TypeMatchCount,
			ValidLevelCount,
			DepthAllowedCount,
			PhaseAllowedCount,
			UniqueAllowedCount,
			NonRepeatedLevelCount,
			ExcludedLevelNames.Num(),
			Candidates.Num(),
			TotalWeight);
		return false;
	}

	float Roll = RandomStream.FRandRange(0.f, TotalWeight);
	for (const FRoomDefinition& Candidate : Candidates)
	{
		Roll -= FMath::Max(0.f, Candidate.Weight);
		if (Roll <= 0.f)
		{
			OutRoom = Candidate;
			return true;
		}
	}

	OutRoom = Candidates.Last();
	return true;
}

bool AssignRoomTypesAndRooms(
	FMA_RunMapData& MapData,
	const UMA_RunMapGenerationData* Config,
	const UMA_RoomPoolData* RoomPool,
	const TSet<FName>& UsedUniqueRoomIDs,
	FName PreviousLevelName,
	FRandomStream& RandomStream)
{
	TSet<FName> ReservedUniqueRoomIDs = UsedUniqueRoomIDs;
	TMap<int32, FName> AssignedLevelNamesByNodeID;
	TMap<int32, ERoomType> AssignedRoomTypesByNodeID;
	TMap<ERoomType, int32> CountedRoomTypeCounts;
	TMap<int32, TMap<ERoomType, int32>> AssignedCountsByFloor;
	TMap<ERoomType, int32> LastAssignedFloorByRoomType;

	for (int32 NodeIndex = 0; NodeIndex < MapData.Nodes.Num(); ++NodeIndex)
	{
		FMA_RunMapNode& Node = MapData.Nodes[NodeIndex];
		TSet<FName> ExcludedLevelNames;
		if (Node.FloorIndex == 0 && !PreviousLevelName.IsNone())
		{
			ExcludedLevelNames.Add(PreviousLevelName);
		}
		for (int32 IncomingNodeID : Node.IncomingNodeIDs)
		{
			if (const FName* IncomingLevelName = AssignedLevelNamesByNodeID.Find(IncomingNodeID))
			{
				if (!IncomingLevelName->IsNone())
				{
					ExcludedLevelNames.Add(*IncomingLevelName);
				}
			}
		}

		if (Node.FloorIndex == 0)
		{
			Node.RoomType = MapData.RegionIndex == 0
				? Config->FirstRegionStartRoomType
				: Config->SubsequentRegionStartRoomType;
		}
		else if (Node.FloorIndex == Config->TotalFloors - 1)
		{
			Node.RoomType = Config->BossRoomType;
		}
		else if (const FMA_RunMapFloorRule* Rule = Config->FindRuleForFloor(Node.FloorIndex))
		{
			Node.RoomType = Rule->bUseFixedRoomType
				? Rule->FixedRoomType
				: PickAdjustedRoomType(
					MapData,
					Config,
					RoomPool,
					*Rule,
					Node,
					NodeIndex,
					ReservedUniqueRoomIDs,
					ExcludedLevelNames,
					CountedRoomTypeCounts,
					AssignedCountsByFloor,
					AssignedRoomTypesByNodeID,
					LastAssignedFloorByRoomType,
					RandomStream);
		}
		else
		{
			Node.RoomType = ERoomType::Combat;
		}

		FRoomDefinition PickedRoom;
		if (!PickRoomForNode(RoomPool, Node.RoomType, Node.AbsoluteDepth, ReservedUniqueRoomIDs, ExcludedLevelNames, RandomStream, PickedRoom))
		{
			UE_LOG(LogTemp, Error, TEXT("[RunMapGenerator] RoomID 배정 실패 | Floor=%d | Depth=%d | Type=%s | ExcludedLevels=%d"),
				Node.FloorIndex,
				Node.AbsoluteDepth,
				*UEnum::GetValueAsString(Node.RoomType),
				ExcludedLevelNames.Num());
			return false;
		}

		Node.RoomID = PickedRoom.RoomID;
		AssignedLevelNamesByNodeID.Add(Node.NodeID, PickedRoom.GetLevelName());
		AssignedRoomTypesByNodeID.Add(Node.NodeID, Node.RoomType);
		AssignedCountsByFloor.FindOrAdd(Node.FloorIndex).FindOrAdd(Node.RoomType)++;
		LastAssignedFloorByRoomType.Add(Node.RoomType, Node.FloorIndex);
		if (const FMA_RunMapRoomTypeDistributionRule* DistributionRule = FindDistributionRule(Config, Node.RoomType))
		{
			if (ShouldCountRoomTypeForDistribution(Config, *DistributionRule, Node.FloorIndex))
			{
				CountedRoomTypeCounts.FindOrAdd(Node.RoomType)++;
			}
		}
		if (PickedRoom.bUnique)
		{
			ReservedUniqueRoomIDs.Add(PickedRoom.RoomID);
		}
	}

	return true;
}
}

bool UMA_RunMapGenerator::GenerateMap(
	const UMA_RunMapGenerationData* Config,
	const UMA_RoomPoolData* RoomPool,
	int32 Seed,
	int32 ActIndex,
	int32 RegionIndex,
	int32 RegionStartDepth,
	const TSet<FName>& UsedUniqueRoomIDs,
	FName PreviousLevelName,
	FMA_RunMapData& OutMap)
{
	OutMap = FMA_RunMapData();

	if (!IsValid(Config) || !IsValid(RoomPool) || Config->TotalFloors < 2)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[RunMapGenerator] 생성 입력값 오류 | ConfigValid=%s | RoomPoolValid=%s | TotalFloors=%d"),
			IsValid(Config) ? TEXT("true") : TEXT("false"),
			IsValid(RoomPool) ? TEXT("true") : TEXT("false"),
			IsValid(Config) ? Config->TotalFloors : INDEX_NONE);
		return false;
	}

	const int32 Attempts = FMath::Max(1, Config->MaxGenerationAttempts);
	for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
	{
		FRandomStream RandomStream(Seed + RegionIndex * 7919 + Attempt * 104729);
		FMA_RunMapData CandidateMap;
		CandidateMap.Seed = Seed;
		CandidateMap.ActIndex = ActIndex;
		CandidateMap.RegionIndex = RegionIndex;
		CandidateMap.RegionStartDepth = RegionStartDepth;

		int32 NextNodeID = 0;
		for (int32 FloorIndex = 0; FloorIndex < Config->TotalFloors; ++FloorIndex)
		{
			int32 NodeCount = 1;
			if (FloorIndex == 0)
			{
				NodeCount = FMath::Max(1, Config->StartNodeCount);
			}
			else if (FloorIndex < Config->TotalFloors - 1)
			{
				NodeCount = RandomStream.RandRange(
					FMath::Max(1, Config->MinNodesPerFloor),
					FMath::Max(Config->MinNodesPerFloor, Config->MaxNodesPerFloor));
			}

			float PreviousX = -FLT_MAX;
			for (int32 ColumnIndex = 0; ColumnIndex < NodeCount; ++ColumnIndex)
			{
				const bool bBossFloor = FloorIndex == Config->TotalFloors - 1;
				const float CenteredColumn = ColumnIndex - (NodeCount - 1) * 0.5f;
				float X = Config->MapWidth * 0.5f + CenteredColumn * Config->NodeXSpacing;
				float Y = FloorIndex * Config->FloorYSpacing;

				const float OffsetScale = bBossFloor ? 0.25f : 1.f;
				X += RandomStream.FRandRange(-Config->NodeRandomOffset.X, Config->NodeRandomOffset.X) * OffsetScale;
				Y += RandomStream.FRandRange(-Config->NodeRandomOffset.Y, Config->NodeRandomOffset.Y) * OffsetScale;

				if (ColumnIndex > 0 && X - PreviousX < Config->MinNodeDistance)
				{
					X = PreviousX + Config->MinNodeDistance;
				}
				PreviousX = X;

				FMA_RunMapNode Node;
				Node.NodeID = NextNodeID++;
				Node.FloorIndex = FloorIndex;
				Node.ColumnIndex = ColumnIndex;
				Node.AbsoluteDepth = RegionStartDepth + FloorIndex;
				Node.Position2D = FVector2D(X, Y);
				CandidateMap.Nodes.Add(Node);
				if (bBossFloor)
				{
					CandidateMap.BossNodeID = Node.NodeID;
				}
			}
		}

		for (int32 FloorIndex = 0; FloorIndex < Config->TotalFloors - 1; ++FloorIndex)
		{
			const TArray<int32> FromIDs = GetNodeIDsOnFloor(CandidateMap, FloorIndex);
			const TArray<int32> ToIDs = GetNodeIDsOnFloor(CandidateMap, FloorIndex + 1);

			if (FromIDs.IsEmpty() || ToIDs.IsEmpty())
			{
				continue;
			}

			// First build a monotonic backbone. It guarantees every source has an outgoing
			// path and every target has an incoming path without creating crossings.
			for (int32 FromIndex = 0; FromIndex < FromIDs.Num(); ++FromIndex)
			{
				const int32 TargetIndex = FromIDs.Num() == 1
					? ToIDs.Num() / 2
					: FMath::RoundToInt(static_cast<float>(FromIndex) * static_cast<float>(ToIDs.Num() - 1) / static_cast<float>(FromIDs.Num() - 1));
				AddUniqueLink(CandidateMap, FromIDs[FromIndex], ToIDs[FMath::Clamp(TargetIndex, 0, ToIDs.Num() - 1)]);
			}

			for (int32 ToIndex = 0; ToIndex < ToIDs.Num(); ++ToIndex)
			{
				const int32 ToID = ToIDs[ToIndex];
				const FMA_RunMapNode* ToNode = FindNodeByID(CandidateMap, ToID);
				if (!ToNode || !ToNode->IncomingNodeIDs.IsEmpty())
				{
					continue;
				}

				const int32 SourceIndex = ToIDs.Num() == 1
					? FromIDs.Num() / 2
					: FMath::RoundToInt(static_cast<float>(ToIndex) * static_cast<float>(FromIDs.Num() - 1) / static_cast<float>(ToIDs.Num() - 1));
				AddLinkIfNonCrossing(CandidateMap, FromIDs[FMath::Clamp(SourceIndex, 0, FromIDs.Num() - 1)], ToID);
			}

			// Add optional extra choices only when they preserve the non-crossing order.
			for (int32 FromIndex = 0; FromIndex < FromIDs.Num(); ++FromIndex)
			{
				const int32 FromID = FromIDs[FromIndex];
				FMA_RunMapNode* FromNode = FindNodeByID(CandidateMap, FromID);
				if (!FromNode)
				{
					continue;
				}

				const int32 DesiredLinks = RandomStream.RandRange(
					FMath::Clamp(Config->MinOutgoingLinks, 1, 3),
					FMath::Clamp(Config->MaxOutgoingLinks, Config->MinOutgoingLinks, 3));
				if (FromNode->ConnectedNodeIDs.Num() >= DesiredLinks)
				{
					continue;
				}

				TArray<int32> SortedTargets = ToIDs;
				SortedTargets.Sort([&CandidateMap, FromNode](int32 A, int32 B)
				{
					const FMA_RunMapNode* NodeA = FindNodeByID(CandidateMap, A);
					const FMA_RunMapNode* NodeB = FindNodeByID(CandidateMap, B);
					if (!NodeA || !NodeB)
					{
						return A < B;
					}
					return FMath::Abs(NodeA->Position2D.X - FromNode->Position2D.X)
						< FMath::Abs(NodeB->Position2D.X - FromNode->Position2D.X);
				});

				for (int32 TargetID : SortedTargets)
				{
					if (FromNode->ConnectedNodeIDs.Num() >= DesiredLinks)
					{
						break;
					}
					if (FromNode->ConnectedNodeIDs.Contains(TargetID))
					{
						continue;
					}
					AddLinkIfNonCrossing(CandidateMap, FromID, TargetID);
				}
			}
		}

		if (!ValidateReachability(CandidateMap, Config->TotalFloors))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] Attempt %d 실패: 도달성/막다른길 검증 실패 | Seed=%d | Region=%d"),
				Attempt,
				Seed,
				RegionIndex);
			continue;
		}

		const int32 CrossingCount = CountLinkCrossings(CandidateMap);
		if (CrossingCount > Config->MaxAllowedCrossings)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] Attempt %d 실패: 연결선 교차 초과 | Seed=%d | Region=%d | Crossings=%d | MaxAllowed=%d"),
				Attempt,
				Seed,
				RegionIndex,
				CrossingCount,
				Config->MaxAllowedCrossings);
			continue;
		}

		if (!AssignRoomTypesAndRooms(CandidateMap, Config, RoomPool, UsedUniqueRoomIDs, PreviousLevelName, RandomStream))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[RunMapGenerator] Attempt %d 실패: RoomType/RoomID 배정 실패 | Seed=%d | Region=%d | RegionStartDepth=%d"),
				Attempt,
				Seed,
				RegionIndex,
				RegionStartDepth);
			continue;
		}

		OutMap = CandidateMap;
		return true;
	}

	UE_LOG(LogTemp, Error, TEXT("[RunMapGenerator] 맵 생성 실패 | Seed=%d | Region=%d | Attempts=%d"),
		Seed, RegionIndex, Attempts);
	return false;
}
