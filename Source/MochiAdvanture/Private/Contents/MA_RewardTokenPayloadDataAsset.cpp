#include "Contents/MA_RewardTokenPayloadDataAsset.h"

#include "Contents/MA_RewardItemPoolData.h"
#include "Contents/MA_SetEffectDataAsset.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Room/MA_RoomRewardActor.h"

#if WITH_EDITOR
namespace
{
	FGameplayTag MARequestValidationTag(const TCHAR* TagName)
	{
		return FGameplayTag::RequestGameplayTag(FName(TagName), false);
	}

	bool MAMatchesAnyRoot(FGameplayTag TokenTag, const TArray<FGameplayTag>& Roots)
	{
		for (const FGameplayTag& Root : Roots)
		{
			if (Root.IsValid() && TokenTag.MatchesTag(Root))
			{
				return true;
			}
		}

		return false;
	}

	bool MAHasAnyStatModifier(const FMAStatModifier& Modifier)
	{
		return !FMath::IsNearlyZero(Modifier.MaxHealthAdd)
			|| !FMath::IsNearlyZero(Modifier.DamageAdd)
			|| !FMath::IsNearlyZero(Modifier.AttackSpeedAdd)
			|| !FMath::IsNearlyZero(Modifier.SkillCooldownAdd)
			|| !FMath::IsNearlyZero(Modifier.ProjectileSpeedAdd)
			|| !FMath::IsNearlyZero(Modifier.RangeAdd)
			|| Modifier.ProjectileCountAdd != 0
			|| !FMath::IsNearlyZero(Modifier.SpreadAngleAdd)
			|| !FMath::IsNearlyZero(Modifier.MaxSpeedAdd)
			|| !FMath::IsNearlyZero(Modifier.ProjectileScaleAdd)
			|| Modifier.PierceAdd != 0;
	}

	bool MAHasAnyStatScaleModifier(const FMAStatScaleModifier& Modifier)
	{
		return !FMath::IsNearlyZero(Modifier.MaxHealthScale)
			|| !FMath::IsNearlyZero(Modifier.DamageScale)
			|| !FMath::IsNearlyZero(Modifier.AttackSpeedScale)
			|| !FMath::IsNearlyZero(Modifier.SkillCooldownScale)
			|| !FMath::IsNearlyZero(Modifier.ProjectileSpeedScale)
			|| !FMath::IsNearlyZero(Modifier.RangeScale)
			|| !FMath::IsNearlyZero(Modifier.ProjectileCountScale)
			|| !FMath::IsNearlyZero(Modifier.SpreadAngleScale)
			|| !FMath::IsNearlyZero(Modifier.MaxSpeedScale)
			|| !FMath::IsNearlyZero(Modifier.ProjectileScaleScale)
			|| !FMath::IsNearlyZero(Modifier.PierceScale);
	}

	bool MAHasAnyPayloadEffect(const FMA_RewardTokenPayload& Payload)
	{
		return MAHasAnyStatModifier(Payload.StatModifier)
			|| MAHasAnyStatScaleModifier(Payload.StatScaleModifier)
			|| MAHasAnyStatScaleModifier(Payload.FinalStatScaleModifier)
			|| Payload.HealAmount > 0.f
			|| Payload.MaxHealthHealRatio > 0.f
			|| Payload.SoulAmount > 0
			|| !Payload.Grants.IsEmpty();
	}

	using FMARewardTokenPayloadPair = TPair<FGameplayTag, FMA_RewardTokenPayload>;

	TArray<FMARewardTokenPayloadPair> MACopyTokenPayloadPairs(
		const TMap<FGameplayTag, FMA_RewardTokenPayload>& Source)
	{
		TArray<FMARewardTokenPayloadPair> Pairs;
		for (const auto& Pair : Source)
		{
			Pairs.Add(Pair);
		}
		return Pairs;
	}

	void MAReplaceTokenPayloads(
		TMap<FGameplayTag, FMA_RewardTokenPayload>& Target,
		const TArray<FMARewardTokenPayloadPair>& Pairs)
	{
		Target.Empty();
		for (const FMARewardTokenPayloadPair& Pair : Pairs)
		{
			Target.Add(Pair.Key, Pair.Value);
		}
	}

}

void UMA_RewardTokenPayloadDataAsset::SortByTokenTag()
{
	TArray<FMARewardTokenPayloadPair> Pairs = MACopyTokenPayloadPairs(TokenPayloads);
	Pairs.StableSort([](const FMARewardTokenPayloadPair& A, const FMARewardTokenPayloadPair& B)
	{
		return A.Key.ToString().Compare(B.Key.ToString(), ESearchCase::IgnoreCase) < 0;
	});

	MAReplaceTokenPayloads(TokenPayloads, Pairs);
	(void)MarkPackageDirty();
}

void UMA_RewardTokenPayloadDataAsset::SortByDisplayOrder()
{
	TArray<FMARewardTokenPayloadPair> Pairs = MACopyTokenPayloadPairs(TokenPayloads);
	Pairs.StableSort([](const FMARewardTokenPayloadPair& A, const FMARewardTokenPayloadPair& B)
	{
		if (A.Value.DisplayPriority != B.Value.DisplayPriority)
		{
			return A.Value.DisplayPriority < B.Value.DisplayPriority;
		}

		FString AName = A.Value.DisplayName.ToString();
		FString BName = B.Value.DisplayName.ToString();
		if (AName.IsEmpty())
		{
			AName = A.Key.ToString();
		}
		if (BName.IsEmpty())
		{
			BName = B.Key.ToString();
		}

		const int32 NameCompareResult = AName.Compare(BName, ESearchCase::IgnoreCase);
		if (NameCompareResult != 0)
		{
			return NameCompareResult < 0;
		}

		return A.Key.ToString().Compare(B.Key.ToString(), ESearchCase::IgnoreCase) < 0;
	});

	MAReplaceTokenPayloads(TokenPayloads, Pairs);
	(void)MarkPackageDirty();
}

void UMA_RewardTokenPayloadDataAsset::ValidateRewardTokenGraph()
{
	Modify();
	ValidationMessages.Reset();

	int32 WarningCount = 0;
	int32 InfoCount = 0;
	const auto AddMessage = [this, &WarningCount, &InfoCount](const FString& Prefix, const FString& Message)
	{
		if (Prefix == TEXT("Warning"))
		{
			++WarningCount;
		}
		else
		{
			++InfoCount;
		}

		ValidationMessages.Add(FString::Printf(TEXT("[%s] %s"), *Prefix, *Message));
	};

	const FGameplayTag SetTokenRoot = MARequestValidationTag(TEXT("Set.Token"));
	const FGameplayTag SetTierRoot = MARequestValidationTag(TEXT("Set.Tier"));
	const FGameplayTag SetEffectRoot = MARequestValidationTag(TEXT("Set.Effect"));
	const FGameplayTag StateEffectRoot = MARequestValidationTag(TEXT("State.Effect"));
	const FGameplayTag AttackEffectRoot = MARequestValidationTag(TEXT("Attack.Effect"));

	const TArray<FGameplayTag> AllowedTokenRoots = {
		MARequestValidationTag(TEXT("State.Stat")),
		MARequestValidationTag(TEXT("State.Skill")),
		MARequestValidationTag(TEXT("State.Effect")),
		MARequestValidationTag(TEXT("State.CC")),
		MARequestValidationTag(TEXT("State.Immune")),
		MARequestValidationTag(TEXT("State.Reward")),
		MARequestValidationTag(TEXT("Attack")),
		SetTokenRoot,
		SetTierRoot
	};

	for (const TPair<FGameplayTag, FMA_RewardTokenPayload>& Pair : TokenPayloads)
	{
		const FGameplayTag TokenTag = Pair.Key;
		const FMA_RewardTokenPayload& Payload = Pair.Value;
		const FString TokenString = TokenTag.ToString();

		if (!TokenTag.IsValid())
		{
			AddMessage(TEXT("Warning"), TEXT("TokenPayloads에 유효하지 않은 Tag Key가 있습니다."));
			continue;
		}

		if (!MAMatchesAnyRoot(TokenTag, AllowedTokenRoots))
		{
			AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: Reward Token으로 허용된 루트가 아닙니다."), *TokenString));
		}

		if (Payload.bShowInRunOverview)
		{
			if (Payload.DisplayName.IsEmpty())
			{
				AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: RunOverview 표시 대상인데 DisplayName이 비어 있습니다."), *TokenString));
			}
			if (Payload.Description.IsEmpty())
			{
				AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: RunOverview 표시 대상인데 Description이 비어 있습니다."), *TokenString));
			}
		}

		if (TokenTag.MatchesTag(SetTierRoot) && !MAHasAnyPayloadEffect(Payload))
		{
			AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: Set.Tier인데 실제 적용 payload가 비어 있습니다."), *TokenString));
		}

		for (const FRewardGrantData& Grant : Payload.Grants)
		{
			if (Grant.ProjectileEffectModifier && Grant.GrantedTags.IsEmpty())
			{
				AddMessage(TEXT("Info"), FString::Printf(TEXT("%s: ProjectileEffectModifier만 직접 스택합니다. 태그/Registry 없이도 동작합니다."), *TokenString));
			}
			if (Grant.PassiveEffectModifier && Grant.GrantedTags.IsEmpty())
			{
				AddMessage(TEXT("Info"), FString::Printf(TEXT("%s: PassiveEffectModifier만 직접 스택합니다. 태그/Registry 없이도 동작합니다."), *TokenString));
			}

			for (const FGameplayTag& GrantedTag : Grant.GrantedTags)
			{
				const bool bLooksLikeEffectState = GrantedTag.MatchesTag(SetEffectRoot)
					|| GrantedTag.MatchesTag(StateEffectRoot)
					|| GrantedTag.MatchesTag(AttackEffectRoot);

				if (bLooksLikeEffectState && !Grant.ProjectileEffectModifier && !Grant.PassiveEffectModifier)
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: %s는 상태 태그로만 부여됩니다. 실제 gameplay effect가 필요하면 payload에 EffectModifier를 넣으세요. 조건/UI용이면 정상입니다."),
						*TokenString,
						*GrantedTag.ToString()));
				}
			}
		}
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	const UMA_RewardItemPoolData* RewardItemPool = Settings ? Settings->RewardItemPool.LoadSynchronous() : nullptr;
	if (RewardItemPool)
	{
		for (const TPair<TSoftClassPtr<AMA_RoomRewardActor>, EMA_RewardRarity>& RewardEntry : RewardItemPool->ItemRarityMap)
		{
			const TSubclassOf<AMA_RoomRewardActor> RewardClass = RewardEntry.Key.LoadSynchronous();
			const AMA_RoomRewardActor* RewardCDO = RewardClass ? RewardClass->GetDefaultObject<AMA_RoomRewardActor>() : nullptr;
			const FString RewardName = RewardEntry.Key.ToSoftObjectPath().ToString();
			if (!RewardCDO)
			{
				AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: Reward class를 로드할 수 없습니다."), *RewardName));
				continue;
			}

			for (const TPair<FGameplayTag, int32>& TokenEntry : RewardCDO->GetEffectTokens())
			{
				if (TokenEntry.Key.IsValid() && TokenEntry.Value != 0 && !TokenPayloads.Contains(TokenEntry.Key))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: EffectTokens의 %s payload가 TokenPayloads에 없습니다."),
						*RewardName,
						*TokenEntry.Key.ToString()));
				}
				if (TokenEntry.Key.IsValid() && TokenEntry.Value != 0 && TokenEntry.Key.MatchesTag(SetTokenRoot))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: EffectTokens의 %s는 Set.Token.*입니다. 세트 누적은 SetTokens에 넣으세요."),
						*RewardName,
						*TokenEntry.Key.ToString()));
				}
			}

			for (const TPair<FGameplayTag, int32>& TokenEntry : RewardCDO->GetSetTokens())
			{
				if (!TokenEntry.Key.IsValid() || TokenEntry.Value == 0)
				{
					continue;
				}

				if (!TokenEntry.Key.MatchesTag(SetTokenRoot))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: SetTokens의 %s는 Set.Token.*이 아닙니다."),
						*RewardName,
						*TokenEntry.Key.ToString()));
				}
				if (!TokenPayloads.Contains(TokenEntry.Key))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: SetTokens의 %s payload가 TokenPayloads에 없습니다."),
						*RewardName,
						*TokenEntry.Key.ToString()));
				}
			}

			for (const FMA_RewardSetTokenGroup& RandomSet : RewardCDO->GetRandomSetTokenGroups())
			{
				for (const TPair<FGameplayTag, int32>& TokenEntry : RandomSet.SetTokens)
				{
					if (!TokenEntry.Key.IsValid() || TokenEntry.Value == 0)
					{
						continue;
					}

					if (!TokenEntry.Key.MatchesTag(SetTokenRoot))
					{
						AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: RandomSetTokenGroups의 %s는 Set.Token.*이 아닙니다."),
							*RewardName,
							*TokenEntry.Key.ToString()));
					}
					if (!TokenPayloads.Contains(TokenEntry.Key))
					{
						AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: RandomSetTokenGroups의 %s payload가 TokenPayloads에 없습니다."),
							*RewardName,
							*TokenEntry.Key.ToString()));
					}
				}
			}
		}
	}
	else
	{
		AddMessage(TEXT("Warning"), TEXT("RunSystemSettings.RewardItemPool을 로드할 수 없어 RewardActor 토큰 검증을 건너뜁니다."));
	}

	const UMA_SetEffectDataAsset* SetEffectData = Settings ? Settings->SetEffectData.LoadSynchronous() : nullptr;
	if (SetEffectData)
	{
		for (const FMA_SetEffectDefinition& Definition : SetEffectData->SetEffects)
		{
			if (!Definition.SetTokenTag.IsValid())
			{
				AddMessage(TEXT("Warning"), TEXT("SetEffectData에 유효하지 않은 SetTokenTag가 있습니다."));
				continue;
			}

			if (!Definition.SetTokenTag.MatchesTag(SetTokenRoot))
			{
				AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: SetTokenTag가 Set.Token.*이 아닙니다."), *Definition.SetTokenTag.ToString()));
			}
			if (!TokenPayloads.Contains(Definition.SetTokenTag))
			{
				AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: Set.Token 표시 payload가 TokenPayloads에 없습니다."), *Definition.SetTokenTag.ToString()));
			}

			for (const FMA_SetEffectTier& Tier : Definition.Tiers)
			{
				if (Tier.RequiredCount <= 0)
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: RequiredCount가 0 이하인 티어가 있습니다."), *Definition.SetTokenTag.ToString()));
				}
				if (!Tier.GrantedPayloadToken.IsValid())
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: 유효하지 않은 GrantedPayloadToken 티어가 있습니다."), *Definition.SetTokenTag.ToString()));
					continue;
				}
				if (!Tier.GrantedPayloadToken.MatchesTag(SetTierRoot))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: GrantedPayloadToken %s가 Set.Tier.*가 아닙니다."),
						*Definition.SetTokenTag.ToString(),
						*Tier.GrantedPayloadToken.ToString()));
				}
				if (!TokenPayloads.Contains(Tier.GrantedPayloadToken))
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: Set tier payload %s가 TokenPayloads에 없습니다."),
						*Definition.SetTokenTag.ToString(),
						*Tier.GrantedPayloadToken.ToString()));
				}
				if (Tier.GrantedPayloadCount <= 0)
				{
					AddMessage(TEXT("Warning"), FString::Printf(TEXT("%s: %s의 GrantedPayloadCount가 0 이하입니다."),
						*Definition.SetTokenTag.ToString(),
						*Tier.GrantedPayloadToken.ToString()));
				}
			}
		}
	}
	else
	{
		AddMessage(TEXT("Warning"), TEXT("RunSystemSettings.SetEffectData를 로드할 수 없어 SetEffect 검증을 건너뜁니다."));
	}

	if (ValidationMessages.IsEmpty())
	{
		ValidationMessages.Add(TEXT("[OK] Reward Token graph validation passed."));
	}
	else
	{
		ValidationMessages.Insert(
			FString::Printf(TEXT("[Summary] Warnings=%d, Info=%d"), WarningCount, InfoCount),
			0);
	}

	for (const FString& Message : ValidationMessages)
	{
		UE_LOG(LogTemp, Log, TEXT("[RewardTokenValidation] %s"), *Message);
	}

	MarkPackageDirty();
}
#endif
