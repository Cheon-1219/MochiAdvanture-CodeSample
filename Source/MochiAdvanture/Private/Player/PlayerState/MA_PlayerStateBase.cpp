// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/PlayerState/MA_PlayerStateBase.h"

#include "GameFramework/DamageType.h"

namespace
{
	bool IsZeroStatScaleModifier(const FMAStatScaleModifier& Modifier)
	{
		return Modifier.MaxHealthScale == 0.f
			&& Modifier.DamageScale == 0.f
			&& Modifier.AttackSpeedScale == 0.f
			&& Modifier.SkillCooldownScale == 0.f
			&& Modifier.ProjectileSpeedScale == 0.f
			&& Modifier.RangeScale == 0.f
			&& Modifier.ProjectileCountScale == 0.f
			&& Modifier.SpreadAngleScale == 0.f
			&& Modifier.MaxSpeedScale == 0.f
			&& Modifier.ProjectileScaleScale == 0.f
			&& Modifier.PierceScale == 0.f;
	}

	void AccumulateStatScaleModifier(FMAStatScaleModifier& Target, const FMAStatScaleModifier& Source)
	{
		Target.MaxHealthScale += Source.MaxHealthScale;
		Target.DamageScale += Source.DamageScale;
		Target.AttackSpeedScale += Source.AttackSpeedScale;
		Target.SkillCooldownScale += Source.SkillCooldownScale;
		Target.ProjectileSpeedScale += Source.ProjectileSpeedScale;
		Target.RangeScale += Source.RangeScale;
		Target.ProjectileCountScale += Source.ProjectileCountScale;
		Target.SpreadAngleScale += Source.SpreadAngleScale;
		Target.MaxSpeedScale += Source.MaxSpeedScale;
		Target.ProjectileScaleScale += Source.ProjectileScaleScale;
		Target.PierceScale += Source.PierceScale;
	}

	void MultiplyFinalStatScaleModifier(FMAStatScaleMultiplierSet& Target, const FMAStatScaleModifier& Source)
	{
		Target.MaxHealth *= 1.f + Source.MaxHealthScale;
		Target.Damage *= 1.f + Source.DamageScale;
		Target.AttackSpeed *= 1.f + Source.AttackSpeedScale;
		Target.SkillCooldown *= 1.f + Source.SkillCooldownScale;
		Target.ProjectileSpeed *= 1.f + Source.ProjectileSpeedScale;
		Target.Range *= 1.f + Source.RangeScale;
		Target.ProjectileCount *= 1.f + Source.ProjectileCountScale;
		Target.SpreadAngle *= 1.f + Source.SpreadAngleScale;
		Target.MaxSpeed *= 1.f + Source.MaxSpeedScale;
		Target.ProjectileScale *= 1.f + Source.ProjectileScaleScale;
		Target.Pierce *= 1.f + Source.PierceScale;
	}
}

AMA_PlayerStateBase::AMA_PlayerStateBase()
{
}

void AMA_PlayerStateBase::BeginPlay()
{
	Super::BeginPlay();
	FinalStats = PreClampStats = BaseStats;
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::AddPersistentTag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;
	
	PersistentTags.AddTag(InTag);
	RefreshColor();
	OnPersistentTagsChanged.Broadcast(InTag, true);
}

void AMA_PlayerStateBase::AddPersistentTags(const FGameplayTagContainer& InTags)
{
	PersistentTags.AppendTags(InTags);
	RefreshColor();
	
	for (const auto InTag : InTags)
	{
		OnPersistentTagsChanged.Broadcast(InTag, true);
	}
}

void AMA_PlayerStateBase::RemovePersistentTag(FGameplayTag InTag)
{
	if (!InTag.IsValid()) return;
	
	PersistentTags.RemoveTag(InTag);
	RefreshColor();
	OnPersistentTagsChanged.Broadcast(InTag, false);
}

void AMA_PlayerStateBase::RemovePersistentTags(const FGameplayTagContainer& InTags)
{
	PersistentTags.RemoveTags(InTags);
	RefreshColor();
	for (const auto InTag : InTags)
	{
		OnPersistentTagsChanged.Broadcast(InTag, false);
	}
}

bool AMA_PlayerStateBase::HasPersistentTag(FGameplayTag InTag) const
{
	return PersistentTags.HasTag(InTag);
}

bool AMA_PlayerStateBase::HasAllPersistentTags(const FGameplayTagContainer& InTags) const
{
	return PersistentTags.HasAll(InTags);
}

bool AMA_PlayerStateBase::HasAnyPersistentTags(const FGameplayTagContainer& InTags) const
{
	return PersistentTags.HasAny(InTags);
}

const FGameplayTagContainer& AMA_PlayerStateBase::GetPersistentTags() const
{
	return PersistentTags;
}

void AMA_PlayerStateBase::AddStatModifier(const FMAStatModifier& Modifier)
{
	PendingModifier = Modifier;
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::AddStatScaleModifier(const FMAStatScaleModifier& Modifier)
{
	if (!IsZeroStatScaleModifier(Modifier))
	{
		StatScaleModifiers.Add(Modifier);
	}
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::AddFinalStatScaleModifier(const FMAStatScaleModifier& Modifier)
{
	if (!IsZeroStatScaleModifier(Modifier))
	{
		FinalStatScaleModifiers.Add(Modifier);
	}
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::SetComboFinalStatScale(float Scale)
{
	const float ClampedScale = FMath::Max(0.f, Scale);

	FMAStatScaleModifier NewModifier;
	NewModifier.DamageScale = ClampedScale;
	NewModifier.AttackSpeedScale = ClampedScale;
	NewModifier.SkillCooldownScale = ClampedScale;
	NewModifier.ProjectileSpeedScale = ClampedScale;
	NewModifier.RangeScale = ClampedScale;
	NewModifier.MaxSpeedScale = ClampedScale;
	NewModifier.ProjectileScaleScale = ClampedScale;

	ComboFinalStatScaleModifier = NewModifier;
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::AddStatModifiers(const FMAStatModifier& Modifier, const FMAStatScaleModifier& ScaleModifier)
{
	PendingModifier = Modifier;
	if (!IsZeroStatScaleModifier(ScaleModifier))
	{
		StatScaleModifiers.Add(ScaleModifier);
	}
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::AddStatModifiersWithFinalScale(
	const FMAStatModifier& Modifier,
	const FMAStatScaleModifier& ScaleModifier,
	const FMAStatScaleModifier& FinalScaleModifier)
{
	PendingModifier = Modifier;
	if (!IsZeroStatScaleModifier(ScaleModifier))
	{
		StatScaleModifiers.Add(ScaleModifier);
	}
	if (!IsZeroStatScaleModifier(FinalScaleModifier))
	{
		FinalStatScaleModifiers.Add(FinalScaleModifier);
	}
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::ClearAllStatModifier()
{
	PendingModifier = FMAStatModifier{};
	StatScaleModifiers.Reset();
	FinalStatScaleModifiers.Reset();
	DamageTypeScaleModifiers.Reset();
	RecalculateFinalStats();
}

void AMA_PlayerStateBase::RecalculateFinalStats()
{
	PreClampStats.Damage += PendingModifier.DamageAdd;
	PreClampStats.AttackSpeed += PendingModifier.AttackSpeedAdd;
	PreClampStats.SkillCooldown += PendingModifier.SkillCooldownAdd;
	PreClampStats.MaxHealth += PendingModifier.MaxHealthAdd;
	PreClampStats.MaxSpeed += PendingModifier.MaxSpeedAdd;
	PreClampStats.ProjectileCount += PendingModifier.ProjectileCountAdd;
	PreClampStats.ProjectileSpeed += PendingModifier.ProjectileSpeedAdd;
	PreClampStats.Range += PendingModifier.RangeAdd;
	PreClampStats.SpreadAngle += PendingModifier.SpreadAngleAdd;
	PreClampStats.ProjectileScale += PendingModifier.ProjectileScaleAdd;
	PreClampStats.Pierce += PendingModifier.PierceAdd;

	PendingModifier = FMAStatModifier{};

	FMAStatScaleModifier TotalScaleModifier;
	for (const FMAStatScaleModifier& ScaleModifier : StatScaleModifiers)
	{
		AccumulateStatScaleModifier(TotalScaleModifier, ScaleModifier);
	}
	FMAPlayerStatSet ScaledStats = ApplyStatScaleModifier(PreClampStats, TotalScaleModifier);
	ScaledStats = ApplyStatScaleMultipliers(ScaledStats, GetFinalStatScaleMultipliers());

	FinalStats = ClampStats(ScaledStats);

	OnFinalStatsChanged.Broadcast(FinalStats);
}

const FMAPlayerStatSet& AMA_PlayerStateBase::GetBaseStats() const
{
	return BaseStats;
}

const FMAPlayerStatSet& AMA_PlayerStateBase::GetFinalStats() const
{
	return FinalStats;
}

const FMAPlayerStatSet& AMA_PlayerStateBase::GetPreClampStats() const
{
	return PreClampStats;
}

FMAStatScaleMultiplierSet AMA_PlayerStateBase::GetStatScaleMultipliers() const
{
	FMAStatScaleMultiplierSet Multipliers;
	FMAStatScaleModifier TotalScaleModifier;
	for (const FMAStatScaleModifier& Modifier : StatScaleModifiers)
	{
		AccumulateStatScaleModifier(TotalScaleModifier, Modifier);
	}

	Multipliers.MaxHealth += TotalScaleModifier.MaxHealthScale;
	Multipliers.Damage += TotalScaleModifier.DamageScale;
	Multipliers.AttackSpeed += TotalScaleModifier.AttackSpeedScale;
	Multipliers.SkillCooldown += TotalScaleModifier.SkillCooldownScale;
	Multipliers.ProjectileSpeed += TotalScaleModifier.ProjectileSpeedScale;
	Multipliers.Range += TotalScaleModifier.RangeScale;
	Multipliers.ProjectileCount += TotalScaleModifier.ProjectileCountScale;
	Multipliers.SpreadAngle += TotalScaleModifier.SpreadAngleScale;
	Multipliers.MaxSpeed += TotalScaleModifier.MaxSpeedScale;
	Multipliers.ProjectileScale += TotalScaleModifier.ProjectileScaleScale;
	Multipliers.Pierce += TotalScaleModifier.PierceScale;

	return Multipliers;
}

FMAStatScaleMultiplierSet AMA_PlayerStateBase::GetFinalStatScaleMultipliers() const
{
	FMAStatScaleMultiplierSet Multipliers;
	for (const FMAStatScaleModifier& Modifier : FinalStatScaleModifiers)
	{
		MultiplyFinalStatScaleModifier(Multipliers, Modifier);
	}
	MultiplyFinalStatScaleModifier(Multipliers, ComboFinalStatScaleModifier);

	return Multipliers;
}

void AMA_PlayerStateBase::AddDamageTypeScaleModifier(const FMA_DamageTypeScaleModifier& Modifier)
{
	if (!Modifier.DamageTypeClass || FMath::IsNearlyZero(Modifier.DamageScale))
	{
		return;
	}

	DamageTypeScaleModifiers.Add(Modifier);
}

float AMA_PlayerStateBase::GetDamageTypeScaleMultiplier(TSubclassOf<UDamageType> DamageTypeClass) const
{
	if (!DamageTypeClass)
	{
		return 1.f;
	}

	float TotalScale = 0.f;
	for (const FMA_DamageTypeScaleModifier& Modifier : DamageTypeScaleModifiers)
	{
		if (!Modifier.DamageTypeClass)
		{
			continue;
		}

		const UClass* IncomingClass = DamageTypeClass.Get();
		const UClass* ModifierClass = Modifier.DamageTypeClass.Get();
		if (IncomingClass && ModifierClass && IncomingClass->IsChildOf(ModifierClass))
		{
			TotalScale += Modifier.DamageScale;
		}
	}

	return FMath::Max(0.f, 1.f + TotalScale);
}

float AMA_PlayerStateBase::ApplyDamageTypeScale(float Damage, TSubclassOf<UDamageType> DamageTypeClass) const
{
	if (Damage <= 0.f)
	{
		return Damage;
	}

	return Damage * GetDamageTypeScaleMultiplier(DamageTypeClass);
}

const FMAStatModifier& AMA_PlayerStateBase::GetPendingModifier() const
{
	return PendingModifier;
}

UMaterialInterface* AMA_PlayerStateBase::GetFinalColor() const
{
	return FinalColor;
}

FName AMA_PlayerStateBase::SelectColor() const
{
	static const FGameplayTag RedTag   = FGameplayTag::RequestGameplayTag(TEXT("Attack.Color.Red"));
	static const FGameplayTag BlueTag  = FGameplayTag::RequestGameplayTag(TEXT("Attack.Color.Blue"));
	static const FGameplayTag GreenTag = FGameplayTag::RequestGameplayTag(TEXT("Attack.Color.Green"));

	int32 Mask = 0;

	if (PersistentTags.HasTag(RedTag))
	{
		Mask |= 1;
	}

	if (PersistentTags.HasTag(BlueTag))
	{
		Mask |= 2;
	}

	if (PersistentTags.HasTag(GreenTag))
	{
		Mask |= 4;
	}

	switch (Mask)
	{
	case 1:  return TEXT("Red");
	case 2:  return TEXT("Blue");
	case 3:  return TEXT("RedBlue");
	case 4:  return TEXT("Green");
	case 5:  return TEXT("RedGreen");
	case 6:  return TEXT("BlueGreen");
	case 7:  return TEXT("RedBlueGreen");
	default: return TEXT("Base");
	}
}

void AMA_PlayerStateBase::RefreshColor()
{
	FName ColorKey = SelectColor();

	if (AllColors.Contains(ColorKey))
	{
		FinalColor = AllColors[ColorKey];
	}
}

FMAPlayerStatSet AMA_PlayerStateBase::ApplyStatScaleModifier(FMAPlayerStatSet Stats, const FMAStatScaleModifier& Modifier) const
{
	Stats.MaxHealth += Stats.MaxHealth * Modifier.MaxHealthScale;
	Stats.Damage += Stats.Damage * Modifier.DamageScale;
	Stats.AttackSpeed += Stats.AttackSpeed * Modifier.AttackSpeedScale;
	Stats.SkillCooldown += Stats.SkillCooldown * Modifier.SkillCooldownScale;
	Stats.ProjectileSpeed += Stats.ProjectileSpeed * Modifier.ProjectileSpeedScale;
	Stats.Range += Stats.Range * Modifier.RangeScale;
	Stats.ProjectileCount += FMath::RoundToInt(static_cast<float>(Stats.ProjectileCount) * Modifier.ProjectileCountScale);
	Stats.SpreadAngle += Stats.SpreadAngle * Modifier.SpreadAngleScale;
	Stats.MaxSpeed += Stats.MaxSpeed * Modifier.MaxSpeedScale;
	Stats.ProjectileScale += Stats.ProjectileScale * Modifier.ProjectileScaleScale;
	Stats.Pierce += FMath::RoundToInt(static_cast<float>(Stats.Pierce) * Modifier.PierceScale);
	return Stats;
}

FMAPlayerStatSet AMA_PlayerStateBase::ApplyStatScaleMultipliers(FMAPlayerStatSet Stats, const FMAStatScaleMultiplierSet& Multipliers) const
{
	Stats.MaxHealth *= Multipliers.MaxHealth;
	Stats.Damage *= Multipliers.Damage;
	Stats.AttackSpeed *= Multipliers.AttackSpeed;
	Stats.SkillCooldown *= Multipliers.SkillCooldown;
	Stats.ProjectileSpeed *= Multipliers.ProjectileSpeed;
	Stats.Range *= Multipliers.Range;
	Stats.ProjectileCount = FMath::RoundToInt(static_cast<float>(Stats.ProjectileCount) * Multipliers.ProjectileCount);
	Stats.SpreadAngle *= Multipliers.SpreadAngle;
	Stats.MaxSpeed *= Multipliers.MaxSpeed;
	Stats.ProjectileScale *= Multipliers.ProjectileScale;
	Stats.Pierce = FMath::RoundToInt(static_cast<float>(Stats.Pierce) * Multipliers.Pierce);
	return Stats;
}

FMAPlayerStatSet AMA_PlayerStateBase::ClampStats(FMAPlayerStatSet Stats)
{
	Stats.Damage = FMath::Clamp(Stats.Damage, 1.0f, 9999.f);
	Stats.AttackSpeed = FMath::Clamp(Stats.AttackSpeed, 0.5f, 30.f);
	Stats.SkillCooldown = FMath::Clamp(Stats.SkillCooldown, 0.1f, 9999.f);
	Stats.MaxHealth = FMath::Clamp(Stats.MaxHealth, 1.0f, 9999.f);
	Stats.MaxSpeed = FMath::Clamp(Stats.MaxSpeed, 100.f, 9999.f);
	Stats.ProjectileCount = FMath::Clamp(Stats.ProjectileCount, 1, 50.f);
	Stats.ProjectileSpeed = FMath::Clamp(Stats.ProjectileSpeed, 100.f, 9999.f);
	Stats.Range = FMath::Clamp(Stats.Range, 50.0f, 9999.f);
	Stats.SpreadAngle = FMath::Clamp(Stats.SpreadAngle, 0.0f, 360.f);
	Stats.ProjectileScale = FMath::Clamp(Stats.ProjectileScale, 0.1f, 9.f);
	Stats.Pierce = FMath::Clamp(Stats.Pierce, 1, 99);
	return Stats;
}

