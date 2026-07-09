#include "Player/Controller/MA_CheatManager.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagsManager.h"

AMA_PlayerStateBase* UMA_CheatManager::GetPlayerState() const
{
	APlayerController* PC = Cast<APlayerController>(GetOuter());
	if (!PC) return nullptr;

	return PC->GetPlayerState<AMA_PlayerStateBase>();
}

void UMA_CheatManager::MA_AddStat(const FString& StatName, float Value)
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	FMAStatModifier Modifier;

	if (StatName.Equals(TEXT("MaxHealth"), ESearchCase::IgnoreCase))         Modifier.MaxHealthAdd = Value;
	else if (StatName.Equals(TEXT("Damage"), ESearchCase::IgnoreCase))       Modifier.DamageAdd = Value;
	else if (StatName.Equals(TEXT("AttackSpeed"), ESearchCase::IgnoreCase))  Modifier.AttackSpeedAdd = Value;
	else if (StatName.Equals(TEXT("SkillCooldown"), ESearchCase::IgnoreCase)
		|| StatName.Equals(TEXT("DodgeCooldown"), ESearchCase::IgnoreCase)) Modifier.SkillCooldownAdd = Value;
	else if (StatName.Equals(TEXT("ProjectileSpeed"), ESearchCase::IgnoreCase)) Modifier.ProjectileSpeedAdd = Value;
	else if (StatName.Equals(TEXT("Range"), ESearchCase::IgnoreCase))        Modifier.RangeAdd = Value;
	else if (StatName.Equals(TEXT("ProjectileCount"), ESearchCase::IgnoreCase)) Modifier.ProjectileCountAdd = static_cast<int32>(Value);
	else if (StatName.Equals(TEXT("SpreadAngle"), ESearchCase::IgnoreCase))  Modifier.SpreadAngleAdd = Value;
	else if (StatName.Equals(TEXT("MaxSpeed"), ESearchCase::IgnoreCase))     Modifier.MaxSpeedAdd = Value;
	else if (StatName.Equals(TEXT("ProjectileScale"), ESearchCase::IgnoreCase)) Modifier.ProjectileScaleAdd = Value;
	else if (StatName.Equals(TEXT("Pierce"), ESearchCase::IgnoreCase))            Modifier.PierceAdd = static_cast<int32>(Value);
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Cheat] 알 수 없는 스탯 이름: %s\n"
			     "사용 가능: MaxHealth / Damage / AttackSpeed / ProjectileSpeed / Range / "
			     "ProjectileCount / SpreadAngle / MaxSpeed / ProjectileScale / Pierce / SkillCooldown"),
			*StatName);
		return;
	}

	PS->AddStatModifier(Modifier);

	const FMAPlayerStatSet& Final = PS->GetFinalStats();
	UE_LOG(LogTemp, Log, TEXT("[Cheat] %s += %.1f 적용 완료"), *StatName, Value);
	UE_LOG(LogTemp, Log,
		TEXT("[Cheat] FinalStats — MaxHealth:%.1f Damage:%.1f AttackSpeed:%.1f "
		     "SkillCooldown:%.1f MaxSpeed:%.1f ProjectileCount:%d Pierce:%d Range:%.1f"),
		Final.MaxHealth, Final.Damage, Final.AttackSpeed, Final.SkillCooldown,
		Final.MaxSpeed, Final.ProjectileCount, Final.Pierce, Final.Range);
}

void UMA_CheatManager::MA_ClearStats()
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	PS->ClearAllStatModifier();
	UE_LOG(LogTemp, Log, TEXT("[Cheat] 모든 StatModifier 제거 완료."));
}

void UMA_CheatManager::MA_AddTag(const FString& TagName)
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	FGameplayTag Tag = UGameplayTagsManager::Get().RequestGameplayTag(FName(*TagName), false);
	if (!Tag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] 유효하지 않은 태그: %s"), *TagName);
		return;
	}

	PS->AddPersistentTag(Tag);
	UE_LOG(LogTemp, Log, TEXT("[Cheat] 태그 추가: %s"), *TagName);
}

void UMA_CheatManager::MA_RemoveTag(const FString& TagName)
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	FGameplayTag Tag = UGameplayTagsManager::Get().RequestGameplayTag(FName(*TagName), false);
	if (!Tag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] 유효하지 않은 태그: %s"), *TagName);
		return;
	}

	PS->RemovePersistentTag(Tag);
	UE_LOG(LogTemp, Log, TEXT("[Cheat] 태그 제거: %s"), *TagName);
}

void UMA_CheatManager::MA_ListStats()
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	const FMAPlayerStatSet& Final = PS->GetFinalStats();
	UE_LOG(LogTemp, Log, TEXT("[Cheat] ─── FinalStats ───────────────────"));
	UE_LOG(LogTemp, Log, TEXT("  MaxHealth      : %.1f"), Final.MaxHealth);
	UE_LOG(LogTemp, Log, TEXT("  Damage         : %.1f"), Final.Damage);
	UE_LOG(LogTemp, Log, TEXT("  AttackSpeed    : %.1f"), Final.AttackSpeed);
	UE_LOG(LogTemp, Log, TEXT("  SkillCooldown  : %.1f"), Final.SkillCooldown);
	UE_LOG(LogTemp, Log, TEXT("  ProjectileSpeed: %.1f"), Final.ProjectileSpeed);
	UE_LOG(LogTemp, Log, TEXT("  Range          : %.1f"), Final.Range);
	UE_LOG(LogTemp, Log, TEXT("  ProjectileCount: %d"),  Final.ProjectileCount);
	UE_LOG(LogTemp, Log, TEXT("  SpreadAngle    : %.1f"), Final.SpreadAngle);
	UE_LOG(LogTemp, Log, TEXT("  MaxSpeed       : %.1f"), Final.MaxSpeed);
	UE_LOG(LogTemp, Log, TEXT("  ProjectileScale: %.1f"), Final.ProjectileScale);
	UE_LOG(LogTemp, Log, TEXT("  Pierce         : %d"),  Final.Pierce);
	UE_LOG(LogTemp, Log, TEXT("[Cheat] ────────────────────────────────────"));
}

void UMA_CheatManager::MA_GodMode()
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	FMAStatModifier Modifier;
	Modifier.MaxHealthAdd       = 999.f;
	Modifier.DamageAdd          = 999.f;
	Modifier.AttackSpeedAdd     = 999.f;
	Modifier.SkillCooldownAdd   = 999.f;
	Modifier.ProjectileSpeedAdd = 999.f;
	Modifier.RangeAdd           = 999.f;
	Modifier.ProjectileCountAdd = 999;
	Modifier.SpreadAngleAdd     = 999.f;
	Modifier.MaxSpeedAdd        = 999.f;
	Modifier.ProjectileScaleAdd = 999.f;
	Modifier.PierceAdd          = 999;

	PS->AddStatModifier(Modifier);
	UE_LOG(LogTemp, Log, TEXT("[Cheat] GodMode 활성화 — 전투 스탯 +999, SkillCooldown 효율 증가"));
}

void UMA_CheatManager::MA_ListRewards()
{
	APlayerController* PC = Cast<APlayerController>(GetOuter());
	UGameInstance* GI = PC ? PC->GetGameInstance() : nullptr;
	if (!GI)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] GameInstance를 찾을 수 없습니다."));
		return;
	}

	UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
	if (!RunSubsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] RunSubsystem을 찾을 수 없습니다."));
		return;
	}

	const TArray<TSoftClassPtr<AMA_RoomRewardActor>>& Rewards = RunSubsystem->GetRunState().CollectedRewardClasses;
	UE_LOG(LogTemp, Log, TEXT("[Cheat] CollectedRewards: %d"), Rewards.Num());

	if (Rewards.IsEmpty())
	{
		UE_LOG(LogTemp, Log, TEXT("  (None)"));
		return;
	}

	for (int32 Index = 0; Index < Rewards.Num(); ++Index)
	{
		const TSoftClassPtr<AMA_RoomRewardActor>& RewardClassPtr = Rewards[Index];
		FString RewardName = RewardClassPtr.ToSoftObjectPath().GetAssetName();

		UE_LOG(LogTemp, Log, TEXT("  [%d] %s"), Index, *RewardName);
	}
}

void UMA_CheatManager::MA_ListTags()
{
	AMA_PlayerStateBase* PS = GetPlayerState();
	if (!PS)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Cheat] PlayerState를 찾을 수 없습니다."));
		return;
	}

	const FGameplayTagContainer& Tags = PS->GetPersistentTags();
	if (Tags.IsEmpty())
	{
		UE_LOG(LogTemp, Log, TEXT("[Cheat] PersistentTags: (없음)"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[Cheat] ─── PersistentTags ──────────────────"));
	for (const FGameplayTag& Tag : Tags)
	{
		UE_LOG(LogTemp, Log, TEXT("  %s"), *Tag.ToString());
	}
	UE_LOG(LogTemp, Log, TEXT("[Cheat] ────────────────────────────────────────"));
}
