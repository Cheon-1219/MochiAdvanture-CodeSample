// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MA_PlayerHUD.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/WrapBox.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "AI/MA_AICharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameMode/MA_RunGameMode.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Components/MA_ComboComponent.h"
#include "Player/Components/MA_DodgeComponent.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/Dodge/MA_DodgeSkill.h"
#include "Player/MA_CharacterBase.h"
#include "Room/MA_RoomAnchor.h"
#include "Room/MA_RoomExitPortal.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_BoostOverlayWidget.h"
#include "UI/MA_PortalGlowIndicatorWidget.h"

namespace
{
bool GetIndicatorLayerSize(const UCanvasPanel* IndicatorLayer, FVector2D& OutLayerSize)
{
	if (!IndicatorLayer)
	{
		return false;
	}

	OutLayerSize = IndicatorLayer->GetCachedGeometry().GetLocalSize();
	return OutLayerSize.X > 0.f && OutLayerSize.Y > 0.f;
}

FVector2D ClampIndicatorPositionToLayer(const FVector2D& LayerPosition, const FVector2D& LayerSize, float LayerPadding)
{
	const float Padding = FMath::Max(LayerPadding, 0.f);
	return FVector2D(
		FMath::Clamp(LayerPosition.X, Padding, FMath::Max(Padding, LayerSize.X - Padding)),
		FMath::Clamp(LayerPosition.Y, Padding, FMath::Max(Padding, LayerSize.Y - Padding)));
}

bool ProjectWorldLocationToLayerPosition(
	APlayerController* OwningPlayer,
	const UCanvasPanel* IndicatorLayer,
	const FVector& WorldLocation,
	FVector2D& OutLayerPosition)
{
	if (!OwningPlayer || !IndicatorLayer)
	{
		return false;
	}

	FVector2D ProjectedPosition = FVector2D::ZeroVector;
	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(OwningPlayer, WorldLocation, ProjectedPosition, true))
	{
		return false;
	}

	FVector2D LayerSize = FVector2D::ZeroVector;
	if (!GetIndicatorLayerSize(IndicatorLayer, LayerSize))
	{
		return false;
	}

	const FGeometry PlayerScreenGeometry = UWidgetLayoutLibrary::GetPlayerScreenWidgetGeometry(OwningPlayer);
	const FGeometry LayerGeometry = IndicatorLayer->GetCachedGeometry();
	OutLayerPosition = LayerGeometry.AbsoluteToLocal(PlayerScreenGeometry.LocalToAbsolute(ProjectedPosition));
	return true;
}

bool ProjectIndicatorWorldLocation(
	APlayerController* OwningPlayer,
	const UCanvasPanel* IndicatorLayer,
	const FVector& WorldLocation,
	float LayerPadding,
	FVector2D& OutLayerPosition)
{
	FVector2D LayerPosition = FVector2D::ZeroVector;
	if (!ProjectWorldLocationToLayerPosition(OwningPlayer, IndicatorLayer, WorldLocation, LayerPosition))
	{
		return false;
	}

	FVector2D LayerSize = FVector2D::ZeroVector;
	if (!GetIndicatorLayerSize(IndicatorLayer, LayerSize))
	{
		return false;
	}

	OutLayerPosition = ClampIndicatorPositionToLayer(LayerPosition, LayerSize, LayerPadding);
	return true;
}
}

void UMA_PlayerHUD::InitializeHUD(AMA_CharacterBase* InOwnerCharacter)
{
	if (!InOwnerCharacter) return;
	
	if (OwnerCharacter)
	{
		OwnerCharacter->OnRuntimeStatChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleRuntimeStatChanged);
	}
	if (DodgeComponent)
	{
		DodgeComponent->OnDodgeSkillChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleDodgeSkillChanged);
		DodgeComponent->OnDodgeCooldownStarted.RemoveDynamic(this, &UMA_PlayerHUD::HandleDodgeCooldownStarted);
	}
	if (ActiveSkillComponent)
	{
		ActiveSkillComponent->OnActiveSkillSlotChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleActiveSkillSlotChanged);
		ActiveSkillComponent->OnActiveSkillCooldownStarted.RemoveDynamic(this, &UMA_PlayerHUD::HandleActiveSkillCooldownStarted);
	}
	if (ComboComponent)
	{
		ComboComponent->OnComboChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleComboChanged);
	}

	FinishDodgeReadyImpact();
	bWaitingForDodgeReadyImpact = false;
	FinishActiveSkillReadyImpacts();
	
	
	OwnerCharacter = InOwnerCharacter;
	OwnerCharacter->OnRuntimeStatChanged.AddDynamic(this, &UMA_PlayerHUD::HandleRuntimeStatChanged);
	DodgeComponent = OwnerCharacter->GetMADodgeComponent();
	if (DodgeComponent)
	{
		DodgeComponent->OnDodgeSkillChanged.AddDynamic(this, &UMA_PlayerHUD::HandleDodgeSkillChanged);
		DodgeComponent->OnDodgeCooldownStarted.AddDynamic(this, &UMA_PlayerHUD::HandleDodgeCooldownStarted);
	}
	ActiveSkillComponent = OwnerCharacter->GetMAActiveSkillComponent();
	if (ActiveSkillComponent)
	{
		ActiveSkillComponent->OnActiveSkillSlotChanged.AddDynamic(this, &UMA_PlayerHUD::HandleActiveSkillSlotChanged);
		ActiveSkillComponent->OnActiveSkillCooldownStarted.AddDynamic(this, &UMA_PlayerHUD::HandleActiveSkillCooldownStarted);
	}
	ComboComponent = OwnerCharacter->GetMAComboComponent();
	if (ComboComponent)
	{
		ComboComponent->OnComboChanged.AddDynamic(this, &UMA_PlayerHUD::HandleComboChanged);
	}

	// 초기화 시엔 보간 없이 즉시 설정
	const FMAPlayerRuntimeStatSet& Stats = OwnerCharacter->GetRuntimeStats();
	TargetPercent  = Stats.MaxHealth > 0.f ? FMath::Clamp(Stats.CurrentHealth / Stats.MaxHealth, 0.f, 1.f) : 0.f;
	DisplayPercent = TargetPercent;
	DelayedPercent = TargetPercent;

	if (HealthBar) HealthBar->SetPercent(TargetPercent);
	if (DelayedHealthBar) DelayedHealthBar->SetPercent(TargetPercent);

	UpdateHealthBarWidth(Stats.MaxHealth);
	UpdateLowHealthOverlay(Stats);
	UpdateDodgeSkillIcon();
	UpdateDodgeCooldownDisplay();
	UpdateActiveSkillSlots();
	UpdateActiveSkillCooldownDisplays();
	HandleComboChanged(ComboComponent ? ComboComponent->GetComboCount() : 0, ComboComponent ? ComboComponent->GetCurrentStatScale() : 0.f);
}

void UMA_PlayerHUD::PlayBoostOverlay(FName EffectKey, TSubclassOf<UMA_BoostOverlayWidget> OverlayWidgetClass, FLinearColor Color, float Intensity, bool bRefresh)
{
	if (EffectKey.IsNone() || !OverlayWidgetClass)
	{
		return;
	}

	const float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (bRefresh)
	{
		const float* LastPulseTime = LastBoostOverlayPulseTimes.Find(EffectKey);
		if (LastPulseTime && CurrentTime - *LastPulseTime < BoostOverlayMinPulseInterval)
		{
			return;
		}
	}

	TObjectPtr<UMA_BoostOverlayWidget>& OverlayWidget = ActiveBoostOverlayWidgets.FindOrAdd(EffectKey);
	if (IsValid(OverlayWidget) && !OverlayWidget->IsA(OverlayWidgetClass))
	{
		OverlayWidget->OnOverlayFinished.RemoveAll(this);
		OverlayWidget->StopBoostOverlay();
		OverlayWidget->RemoveFromParent();
		OverlayWidget = nullptr;
	}

	if (!IsValid(OverlayWidget))
	{
		OverlayWidget = CreateWidget<UMA_BoostOverlayWidget>(GetOwningPlayer(), OverlayWidgetClass);
		if (!OverlayWidget)
		{
			ActiveBoostOverlayWidgets.Remove(EffectKey);
			return;
		}

		OverlayWidget->AddToViewport(1);
		OverlayWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		OverlayWidget->OnOverlayFinished.AddUObject(this, &UMA_PlayerHUD::HandleBoostOverlayFinished);
	}
	else if (!OverlayWidget->IsInViewport())
	{
		OverlayWidget->AddToViewport(1);
		OverlayWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	LastBoostOverlayPulseTimes.Add(EffectKey, CurrentTime);
	OverlayWidget->PlayBoostOverlay(Color, FMath::Clamp(Intensity, 0.1f, 2.f), bRefresh);
}

void UMA_PlayerHUD::StopBoostOverlay(FName EffectKey)
{
	if (EffectKey.IsNone())
	{
		return;
	}

	if (TObjectPtr<UMA_BoostOverlayWidget>* OverlayWidget = ActiveBoostOverlayWidgets.Find(EffectKey))
	{
		if (IsValid(*OverlayWidget))
		{
			(*OverlayWidget)->StopBoostOverlay();
		}
	}

	LastBoostOverlayPulseTimes.Remove(EffectKey);
}

void UMA_PlayerHUD::HandleBoostOverlayFinished(UMA_BoostOverlayWidget* FinishedWidget)
{
	if (!FinishedWidget)
	{
		return;
	}

	FName FinishedKey;
	for (const TPair<FName, TObjectPtr<UMA_BoostOverlayWidget>>& Entry : ActiveBoostOverlayWidgets)
	{
		if (Entry.Value == FinishedWidget)
		{
			FinishedKey = Entry.Key;
			break;
		}
	}

	if (FinishedKey.IsNone())
	{
		FinishedWidget->OnOverlayFinished.RemoveAll(this);
		FinishedWidget->RemoveFromParent();
		return;
	}

	FinishedWidget->OnOverlayFinished.RemoveAll(this);
	FinishedWidget->RemoveFromParent();
	ActiveBoostOverlayWidgets.Remove(FinishedKey);
	LastBoostOverlayPulseTimes.Remove(FinishedKey);
}

void UMA_PlayerHUD::NativeConstruct()
{
	Super::NativeConstruct();

	if (UWorld* World = GetWorld())
	{
		RunGameMode = World->GetAuthGameMode<AMA_RunGameMode>();
		if (RunGameMode)
		{
			RunGameMode->OnExitPortalsUnlocked.AddDynamic(this, &UMA_PlayerHUD::HandleExitPortalsUnlocked);
			RunGameMode->OnRoomTransitionStarted.AddDynamic(this, &UMA_PlayerHUD::HandleRoomTransitionStarted);
			RunGameMode->OnEnemyRegistered.AddDynamic(this, &UMA_PlayerHUD::HandleEnemyRegistered);
			RunGameMode->OnEnemyUnregistered.AddDynamic(this, &UMA_PlayerHUD::HandleEnemyUnregistered);

			if (RunGameMode->AreExitPortalsUnlocked())
			{
				RefreshTrackedExitPortal();
			}

			for (AActor* Enemy : RunGameMode->GetActiveEnemies())
			{
				HandleEnemyRegistered(Enemy);
			}
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
		if (RunSubsystem)
		{
			RunSubsystem->OnSoulCountChanged.AddDynamic(this, &UMA_PlayerHUD::HandleSoulCountChanged);
			RunSubsystem->OnExperienceChanged.AddDynamic(this, &UMA_PlayerHUD::HandleExperienceChanged);
			RunSubsystem->OnLevelUpStatPointsChanged.AddDynamic(this, &UMA_PlayerHUD::HandleLevelUpStatPointsChanged);
			RunSubsystem->OnRoomEntered.AddDynamic(this, &UMA_PlayerHUD::HandleRoomEntered);
			RunSubsystem->OnRoomsClearedChanged.AddDynamic(this, &UMA_PlayerHUD::HandleRoomsClearedChanged);
			RunSubsystem->OnCurseStackChanged.AddDynamic(this, &UMA_PlayerHUD::HandleCurseStackChanged);
			RunSubsystem->OnRewardCollected.AddDynamic(this, &UMA_PlayerHUD::HandleRewardCollected);
			RunSubsystem->OnOriginChanged.AddDynamic(this, &UMA_PlayerHUD::HandleOriginChanged);
			HandleSoulCountChanged(RunSubsystem->GetTotalSouls());
			HandleExperienceChanged(
				RunSubsystem->GetPlayerLevel(),
				RunSubsystem->GetCurrentExperience(),
				RunSubsystem->GetRequiredExperienceForCurrentLevel(),
				RunSubsystem->IsAtMaxExperienceLevel());
			HandleLevelUpStatPointsChanged(RunSubsystem->GetUnspentStatPoints());

			const FRunState& RunState = RunSubsystem->GetRunState();
			const int32 DisplayDepth = RunState.CurrentDepth + 1;
			if (DepthText)
			{
				DepthText->SetText(FText::AsNumber(DisplayDepth));
			}
			if (RunDepthText)
			{
				RunDepthText->SetText(FText::AsNumber(DisplayDepth));
			}
			HandleRoomsClearedChanged(RunState.RoomsCleared);
			HandleCurseStackChanged(RunState.CurseStack);
			RefreshRunRewardCountText();
			if (RunSubsystem->HasOrigin())
			{
				HandleOriginChanged(RunState.OriginType, RunState.OriginRewardInfo);
			}
			else
			{
				HandleOriginChanged(EMA_OriginType::None, FMA_RewardItemInfo());
			}
		}
	}
}

void UMA_PlayerHUD::NativeDestruct()
{
	if (OwnerCharacter)
	{
		OwnerCharacter->OnRuntimeStatChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleRuntimeStatChanged);
	}
	if (DodgeComponent)
	{
		DodgeComponent->OnDodgeSkillChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleDodgeSkillChanged);
		DodgeComponent->OnDodgeCooldownStarted.RemoveDynamic(this, &UMA_PlayerHUD::HandleDodgeCooldownStarted);
	}
	if (ActiveSkillComponent)
	{
		ActiveSkillComponent->OnActiveSkillSlotChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleActiveSkillSlotChanged);
		ActiveSkillComponent->OnActiveSkillCooldownStarted.RemoveDynamic(this, &UMA_PlayerHUD::HandleActiveSkillCooldownStarted);
	}
	if (ComboComponent)
	{
		ComboComponent->OnComboChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleComboChanged);
	}

	if (RunSubsystem)
	{
		RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleSoulCountChanged);
		RunSubsystem->OnExperienceChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleExperienceChanged);
		RunSubsystem->OnLevelUpStatPointsChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleLevelUpStatPointsChanged);
		RunSubsystem->OnRoomEntered.RemoveDynamic(this, &UMA_PlayerHUD::HandleRoomEntered);
		RunSubsystem->OnRoomsClearedChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleRoomsClearedChanged);
		RunSubsystem->OnCurseStackChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleCurseStackChanged);
		RunSubsystem->OnRewardCollected.RemoveDynamic(this, &UMA_PlayerHUD::HandleRewardCollected);
		RunSubsystem->OnOriginChanged.RemoveDynamic(this, &UMA_PlayerHUD::HandleOriginChanged);
	}

	if (RunGameMode)
	{
		RunGameMode->OnExitPortalsUnlocked.RemoveDynamic(this, &UMA_PlayerHUD::HandleExitPortalsUnlocked);
		RunGameMode->OnRoomTransitionStarted.RemoveDynamic(this, &UMA_PlayerHUD::HandleRoomTransitionStarted);
		RunGameMode->OnEnemyRegistered.RemoveDynamic(this, &UMA_PlayerHUD::HandleEnemyRegistered);
		RunGameMode->OnEnemyUnregistered.RemoveDynamic(this, &UMA_PlayerHUD::HandleEnemyUnregistered);
	}

	for (TPair<FName, TObjectPtr<UMA_BoostOverlayWidget>>& Entry : ActiveBoostOverlayWidgets)
	{
		if (IsValid(Entry.Value))
		{
			Entry.Value->OnOverlayFinished.RemoveAll(this);
			Entry.Value->RemoveFromParent();
		}
	}
	ActiveBoostOverlayWidgets.Empty();
	LastBoostOverlayPulseTimes.Empty();
	TrackedExitPortal.Reset();
	HidePortalGlowIndicator();
	ClearAIIndicators();
	FinishDodgeReadyImpact();
	FinishActiveSkillReadyImpacts();
	DodgeComponent = nullptr;
	ActiveSkillComponent = nullptr;
	ComboComponent = nullptr;
	RunGameMode = nullptr;

	Super::NativeDestruct();
}

void UMA_PlayerHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 메인 체력바: 부드럽게 목표값으로 보간
	if (!FMath::IsNearlyEqual(DisplayPercent, TargetPercent, 0.0005f))
	{
		DisplayPercent = FMath::FInterpTo(DisplayPercent, TargetPercent, InDeltaTime, InterpSpeed);
		HealthBar->SetPercent(DisplayPercent);
	}

	// 잔상 체력바: 메인 바보다 천천히 따라옴
	if (DelayedHealthBar && !FMath::IsNearlyEqual(DelayedPercent, DisplayPercent, 0.001f))
	{
		DelayedPercent = FMath::FInterpTo(DelayedPercent, DisplayPercent, InDeltaTime, DrainSpeed);
		DelayedHealthBar->SetPercent(DelayedPercent);
	}

	UpdateDodgeCooldownDisplay();
	UpdateDodgeReadyImpact(InDeltaTime);
	UpdateActiveSkillCooldownDisplays();
	UpdateActiveSkillReadyImpacts(InDeltaTime);
	UpdateComboVisual(InDeltaTime);
	UpdatePortalGlowIndicator();
	UpdateAIIndicators(InDeltaTime);
}

void UMA_PlayerHUD::HandleRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats)
{
	UpdateHealthBar(Stats);
	UpdateLowHealthOverlay(Stats);
}

void UMA_PlayerHUD::UpdateHealthBar(const FMAPlayerRuntimeStatSet& Stats)
{
	if (!HealthBar) return;

	TargetPercent = Stats.MaxHealth > 0.f ? FMath::Clamp(Stats.CurrentHealth / Stats.MaxHealth, 0.f, 1.f) : 0.f;

	if (CurrentHealthText)
	{
		CurrentHealthText->SetText(FText::AsNumber(FMath::CeilToInt(Stats.CurrentHealth)));
	}

	if (MaxHealthText)
	{
		MaxHealthText->SetText(FText::AsNumber(FMath::CeilToInt(Stats.MaxHealth)));
	}

	UpdateHealthBarWidth(Stats.MaxHealth);
}

void UMA_PlayerHUD::UpdateHealthBarWidth(float MaxHealth)
{
	const float Width = FMath::Max(0.f, MaxHealth * HealthBarWidthMultiplier);

	if (SB_HealthBarRoot)
	{
		SB_HealthBarRoot->SetWidthOverride(Width);
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(SB_HealthBarRoot->Slot))
		{
			FVector2D SlotSize = CanvasSlot->GetSize();
			SlotSize.X = Width;
			CanvasSlot->SetSize(SlotSize);
		}
		return;
	}

	if (SB_HealthBar)
	{
		SB_HealthBar->SetWidthOverride(Width);
	}

	if (SB_DelayedHealthBar)
	{
		SB_DelayedHealthBar->SetWidthOverride(Width);
	}
}

void UMA_PlayerHUD::HandleRoomEntered(const FRunState& NewRunState)
{
	const int32 DisplayDepth = NewRunState.CurrentDepth + 1;
	if (DepthText)
	{
		DepthText->SetText(FText::AsNumber(DisplayDepth));
	}
	if (RunDepthText)
	{
		RunDepthText->SetText(FText::AsNumber(DisplayDepth));
	}

	TrackedExitPortal.Reset();
	HidePortalGlowIndicator();
}

void UMA_PlayerHUD::HandleRoomsClearedChanged(int32 NewRoomsCleared)
{
	if (RunRoomsClearedText)
	{
		RunRoomsClearedText->SetText(FText::AsNumber(NewRoomsCleared));
	}
}

void UMA_PlayerHUD::HandleCurseStackChanged(int32 NewCurseStack)
{
	if (RunCurseText)
	{
		RunCurseText->SetText(FText::AsNumber(NewCurseStack));
	}
}

void UMA_PlayerHUD::HandleSoulCountChanged(int32 NewSoulCount)
{
	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(NewSoulCount));
	}
	if (RunSoulText)
	{
		RunSoulText->SetText(FText::AsNumber(NewSoulCount));
	}
}

void UMA_PlayerHUD::HandleExperienceChanged(int32 NewLevel, int32 CurrentExperience, int32 RequiredExperience, bool bIsMaxLevel)
{
	UpdateExperienceDisplay(NewLevel, CurrentExperience, RequiredExperience, bIsMaxLevel);
	UpdateLevelUpStatPrompt(RunSubsystem ? RunSubsystem->GetUnspentStatPoints() : 0);
}

void UMA_PlayerHUD::HandleLevelUpStatPointsChanged(int32 NewUnspentStatPoints)
{
	UpdateLevelUpStatPrompt(NewUnspentStatPoints);
}

void UMA_PlayerHUD::UpdateExperienceDisplay(int32 NewLevel, int32 CurrentExperience, int32 RequiredExperience, bool bIsMaxLevel)
{
	if (LevelText)
	{
		LevelText->SetText(FText::Format(
			FText::FromString(TEXT("Lv. {0}")),
			FText::AsNumber(FMath::Max(1, NewLevel))));
	}

	if (ExperienceProgressBar)
	{
		const float Percent = bIsMaxLevel
			? 1.f
			: (RequiredExperience > 0
				? FMath::Clamp(static_cast<float>(CurrentExperience) / static_cast<float>(RequiredExperience), 0.f, 1.f)
				: 0.f);
		ExperienceProgressBar->SetPercent(Percent);
	}

	if (ExperienceText)
	{
		if (bIsMaxLevel)
		{
			ExperienceText->SetText(FText::FromString(TEXT("MAX")));
		}
		else
		{
			ExperienceText->SetText(FText::Format(
				FText::FromString(TEXT("{0} / {1}")),
				FText::AsNumber(FMath::Max(0, CurrentExperience)),
				FText::AsNumber(FMath::Max(0, RequiredExperience))));
		}
	}
}

void UMA_PlayerHUD::UpdateLevelUpStatPrompt(int32 UnspentStatPoints)
{
	if (!LevelUpStatPromptText)
	{
		return;
	}

	LevelUpStatPromptText->SetText(LevelUpStatPromptMessage);
	LevelUpStatPromptText->SetVisibility(UnspentStatPoints > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UMA_PlayerHUD::HandleRewardCollected(const FMA_RewardItemInfo& RewardInfo)
{
	RefreshRunRewardCountText();

	if (!RewardIconBox || RewardInfo.Rarity == EMA_RewardRarity::Origin) return;

	UTexture2D* Texture = RewardInfo.Icon.LoadSynchronous();

	USizeBox* SizeBox = NewObject<USizeBox>(this);
	SizeBox->SetWidthOverride(RewardIconSize.X);
	SizeBox->SetHeightOverride(RewardIconSize.Y);

	UImage* IconImage = NewObject<UImage>(this);
	if (Texture)
	{
		IconImage->SetBrushFromTexture(Texture);
	}

	SizeBox->AddChild(IconImage);
	RewardIconBox->AddChild(SizeBox);
}

void UMA_PlayerHUD::HandleOriginChanged(EMA_OriginType OriginType, const FMA_RewardItemInfo& OriginRewardInfo)
{
	ApplyOriginIconToImage(OriginIconImage, OriginType, OriginRewardInfo);
	ApplyOriginIconToImage(RunOriginIconImage, OriginType, OriginRewardInfo);
}

void UMA_PlayerHUD::HandleDodgeSkillChanged(UMA_DodgeSkill* NewDodgeSkill)
{
	UpdateDodgeSkillIcon();
	UpdateDodgeCooldownDisplay();
	FinishDodgeReadyImpact();
	bWaitingForDodgeReadyImpact = false;
}

void UMA_PlayerHUD::HandleDodgeCooldownStarted(float CooldownDuration, float ReadyTime)
{
	(void)ReadyTime;

	if (CooldownDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	FinishDodgeReadyImpact();
	bWaitingForDodgeReadyImpact = true;
}

void UMA_PlayerHUD::HandleActiveSkillSlotChanged(int32 SlotIndex, UMA_ActiveSkill* NewActiveSkill)
{
	(void)NewActiveSkill;

	FinishActiveSkillReadyImpact(SlotIndex);
	if (SlotIndex >= 0 && SlotIndex < 2)
	{
		bWaitingForActiveSkillReadyImpact[SlotIndex] = false;
	}
	UpdateActiveSkillSlot(SlotIndex);
	UpdateActiveSkillCooldownDisplay(SlotIndex);
}

void UMA_PlayerHUD::HandleActiveSkillCooldownStarted(int32 SlotIndex, float CooldownDuration, float ReadyTime)
{
	(void)ReadyTime;

	UpdateActiveSkillCooldownDisplay(SlotIndex);

	if (CooldownDuration <= KINDA_SMALL_NUMBER || SlotIndex < 0 || SlotIndex >= 2)
	{
		return;
	}

	FinishActiveSkillReadyImpact(SlotIndex);
	bWaitingForActiveSkillReadyImpact[SlotIndex] = true;
}

void UMA_PlayerHUD::HandleComboChanged(int32 ComboCount, float StatScale)
{
	(void)StatScale;

	CurrentComboCount = FMath::Max(0, ComboCount);

	if (ComboCount <= 0)
	{
		FinishComboImpact();
		StartComboFadeOut();
		return;
	}

	bComboFadeOutPlaying = false;
	ComboFadeOutElapsed = 0.f;
	ComboBaseFontSize = CalculateComboBaseFontSize(ComboCount);
	SetComboOpacity(1.f);
	if (ComboText)
	{
		ComboText->SetText(FText::AsNumber(ComboCount));
		ComboText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (ComboRoot)
	{
		ComboRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	StartComboImpact(ComboCount);
}

void UMA_PlayerHUD::HandleExitPortalsUnlocked()
{
	RefreshTrackedExitPortal();
}

void UMA_PlayerHUD::HandleEnemyRegistered(AActor* Enemy)
{
	TrackAIIndicator(Cast<AMA_AICharacterBase>(Enemy));
}

void UMA_PlayerHUD::HandleEnemyUnregistered(AActor* Enemy)
{
	UntrackAIIndicator(Cast<AMA_AICharacterBase>(Enemy));
}

void UMA_PlayerHUD::HandleRoomTransitionStarted(FName NextLevelName)
{
	(void)NextLevelName;
	ClearAIIndicators();
}

void UMA_PlayerHUD::RefreshTrackedExitPortal()
{
	TrackedExitPortal.Reset();

	if (!RunGameMode)
	{
		HidePortalGlowIndicator();
		return;
	}

	AMA_RoomAnchor* RoomAnchor = RunGameMode->GetCurrentRoomAnchor();
	ULevel* RoomLevel = IsValid(RoomAnchor) ? RoomAnchor->GetLevel() : nullptr;
	if (!IsValid(RoomLevel))
	{
		HidePortalGlowIndicator();
		return;
	}

	for (AActor* Actor : RoomLevel->Actors)
	{
		AMA_RoomExitPortal* Portal = Cast<AMA_RoomExitPortal>(Actor);
		if (!IsValid(Portal))
		{
			continue;
		}

		if (Portal->IsUnlocked())
		{
			TrackedExitPortal = Portal;
			break;
		}
	}

	UpdatePortalGlowIndicator();
}

void UMA_PlayerHUD::UpdatePortalGlowIndicator()
{
	AMA_RoomExitPortal* Portal = TrackedExitPortal.Get();
	if (!IsValid(Portal) || !Portal->IsUnlocked() || !PortalGlowLayer || !PortalGlowIndicatorClass)
	{
		HidePortalGlowIndicator();
		return;
	}

	APlayerController* OwningPlayer = GetOwningPlayer();
	if (!OwningPlayer)
	{
		HidePortalGlowIndicator();
		return;
	}

	FVector2D WidgetPosition = FVector2D::ZeroVector;
	if (!ProjectIndicatorWorldLocation(OwningPlayer, PortalGlowLayer, Portal->GetActorLocation(), PortalGlowViewportPadding, WidgetPosition))
	{
		HidePortalGlowIndicator();
		return;
	}

	if (!PortalGlowIndicator)
	{
		PortalGlowIndicator = CreateWidget<UMA_PortalGlowIndicatorWidget>(OwningPlayer, PortalGlowIndicatorClass);
		if (!PortalGlowIndicator)
		{
			return;
		}

		UCanvasPanelSlot* CanvasSlot = PortalGlowLayer->AddChildToCanvas(PortalGlowIndicator);
		if (CanvasSlot)
		{
			CanvasSlot->SetAutoSize(true);
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		}
	}

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PortalGlowIndicator->Slot))
	{
		CanvasSlot->SetPosition(WidgetPosition);
	}

	const FLinearColor GlowColor = Portal->GetPortalLightColor().A > 0.f
		? Portal->GetPortalLightColor()
		: PortalGlowFallbackColor;
	PortalGlowIndicator->SetGlowColorAndOpacity(GlowColor, PortalGlowOpacity);
	PortalGlowIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMA_PlayerHUD::HidePortalGlowIndicator()
{
	if (PortalGlowIndicator)
	{
		PortalGlowIndicator->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_PlayerHUD::TrackAIIndicator(AMA_AICharacterBase* AI)
{
	if (!IsValid(AI))
	{
		return;
	}

	for (const FMAHUDTrackedAIIndicator& Entry : TrackedAIIndicators)
	{
		if (Entry.AI == AI)
		{
			return;
		}
	}

	FMAHUDTrackedAIIndicator& Entry = TrackedAIIndicators.AddDefaulted_GetRef();
	Entry.AI = AI;
	Entry.CurrentOpacity = 0.f;
}

void UMA_PlayerHUD::UntrackAIIndicator(AMA_AICharacterBase* AI)
{
	for (int32 Index = TrackedAIIndicators.Num() - 1; Index >= 0; --Index)
	{
		FMAHUDTrackedAIIndicator& Entry = TrackedAIIndicators[Index];
		if (Entry.AI != AI)
		{
			continue;
		}

		if (Entry.Widget)
		{
			Entry.Widget->RemoveFromParent();
		}
		TrackedAIIndicators.RemoveAtSwap(Index);
	}
}

void UMA_PlayerHUD::ClearAIIndicators()
{
	for (FMAHUDTrackedAIIndicator& Entry : TrackedAIIndicators)
	{
		if (Entry.Widget)
		{
			Entry.Widget->RemoveFromParent();
		}
	}
	TrackedAIIndicators.Reset();
}

void UMA_PlayerHUD::UpdateAIIndicators(float DeltaTime)
{
	UCanvasPanel* IndicatorLayer = GetAIIndicatorLayer();
	APlayerController* OwningPlayer = GetOwningPlayer();
	if (!IndicatorLayer || !AIIndicatorWidgetClass || !OwningPlayer)
	{
		for (FMAHUDTrackedAIIndicator& Entry : TrackedAIIndicators)
		{
			if (Entry.Widget)
			{
				Entry.Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
			Entry.CurrentOpacity = 0.f;
		}
		return;
	}

	for (int32 Index = TrackedAIIndicators.Num() - 1; Index >= 0; --Index)
	{
		FMAHUDTrackedAIIndicator& Entry = TrackedAIIndicators[Index];
		AMA_AICharacterBase* AI = Entry.AI.Get();
		if (!IsValid(AI))
		{
			if (Entry.Widget)
			{
				Entry.Widget->RemoveFromParent();
			}
			TrackedAIIndicators.RemoveAtSwap(Index);
			continue;
		}

		FVector2D ScreenPosition = FVector2D::ZeroVector;
		bool bInsideViewport = false;
		const bool bHasScreenPosition = GetAIIndicatorScreenPosition(AI, ScreenPosition, bInsideViewport);
		const float MaxOpacity = FMath::Clamp(AIIndicatorOpacity, 0.f, 1.f);
		const float TargetOpacity = bHasScreenPosition && !bInsideViewport ? MaxOpacity : 0.f;

		if (AIIndicatorFadeDuration <= KINDA_SMALL_NUMBER)
		{
			Entry.CurrentOpacity = TargetOpacity;
		}
		else
		{
			const float FadeSpeed = FMath::Max(MaxOpacity, KINDA_SMALL_NUMBER) / AIIndicatorFadeDuration;
			Entry.CurrentOpacity = FMath::FInterpConstantTo(Entry.CurrentOpacity, TargetOpacity, DeltaTime, FadeSpeed);
		}

		if (Entry.CurrentOpacity <= KINDA_SMALL_NUMBER && TargetOpacity <= KINDA_SMALL_NUMBER)
		{
			if (Entry.Widget)
			{
				Entry.Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
			continue;
		}

		if (!Entry.Widget)
		{
			Entry.Widget = CreateWidget<UMA_PortalGlowIndicatorWidget>(OwningPlayer, AIIndicatorWidgetClass);
			if (!Entry.Widget)
			{
				continue;
			}

			UCanvasPanelSlot* CanvasSlot = IndicatorLayer->AddChildToCanvas(Entry.Widget);
			if (CanvasSlot)
			{
				CanvasSlot->SetAutoSize(true);
				CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			}
		}

		if (bHasScreenPosition)
		{
			if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Entry.Widget->Slot))
			{
				CanvasSlot->SetPosition(ScreenPosition);
			}
		}

		Entry.Widget->SetGlowColorAndOpacity(AIIndicatorColor, Entry.CurrentOpacity);
		Entry.Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

bool UMA_PlayerHUD::GetAIIndicatorScreenPosition(AMA_AICharacterBase* AI, FVector2D& OutScreenPosition, bool& bOutInsideViewport) const
{
	bOutInsideViewport = false;

	APlayerController* OwningPlayer = GetOwningPlayer();
	UCanvasPanel* IndicatorLayer = GetAIIndicatorLayer();
	if (!IsValid(AI) || !OwningPlayer || !IndicatorLayer)
	{
		return false;
	}

	if (!ProjectIndicatorWorldLocation(OwningPlayer, IndicatorLayer, AI->GetActorLocation(), AIIndicatorViewportPadding, OutScreenPosition))
	{
		return false;
	}

	FVector2D LayerPosition = FVector2D::ZeroVector;
	if (!ProjectWorldLocationToLayerPosition(OwningPlayer, IndicatorLayer, AI->GetActorLocation() + AIIndicatorWorldOffset, LayerPosition))
	{
		return false;
	}

	FVector2D LayerSize = FVector2D::ZeroVector;
	if (!GetIndicatorLayerSize(IndicatorLayer, LayerSize))
	{
		return false;
	}

	if (const USkeletalMeshComponent* MeshComp = AI->GetMesh())
	{
		const FBoxSphereBounds MeshBounds = MeshComp->Bounds;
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
					FVector2D CornerScreenPosition = FVector2D::ZeroVector;
					if (ProjectWorldLocationToLayerPosition(OwningPlayer, IndicatorLayer, Corner, CornerScreenPosition))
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

		if (bProjectedAnyCorner)
		{
			bOutInsideViewport = MinScreen.X <= LayerSize.X
				&& MaxScreen.X >= 0.f
				&& MinScreen.Y <= LayerSize.Y
				&& MaxScreen.Y >= 0.f;
		}
	}

	if (!bOutInsideViewport)
	{
		bOutInsideViewport = LayerPosition.X >= 0.f
			&& LayerPosition.X <= LayerSize.X
			&& LayerPosition.Y >= 0.f
			&& LayerPosition.Y <= LayerSize.Y;
	}
	return true;
}

UCanvasPanel* UMA_PlayerHUD::GetAIIndicatorLayer() const
{
	return AIIndicatorLayer ? AIIndicatorLayer.Get() : PortalGlowLayer.Get();
}

void UMA_PlayerHUD::RefreshRunRewardCountText() const
{
	if (!RunRewardCountText)
	{
		return;
	}

	const int32 RewardCount = RunSubsystem
		? RunSubsystem->GetRunState().CollectedRewardInfos.Num()
		: 0;
	RunRewardCountText->SetText(FText::AsNumber(RewardCount));
}

void UMA_PlayerHUD::ApplyOriginIconToImage(UImage* TargetImage, EMA_OriginType OriginType, const FMA_RewardItemInfo& OriginRewardInfo)
{
	if (!TargetImage)
	{
		return;
	}

	UTexture2D* Texture = nullptr;
	if (OriginType != EMA_OriginType::None)
	{
		Texture = OriginRewardInfo.Icon.LoadSynchronous();
	}
	else if (!NoOriginIcon.IsNull())
	{
		Texture = NoOriginIcon.LoadSynchronous();
	}

	if (Texture)
	{
		TargetImage->SetBrushFromTexture(Texture, true);
		TargetImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		return;
	}

	if (OriginType != EMA_OriginType::None)
	{
		TargetImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMA_PlayerHUD::UpdateLowHealthOverlay(const FMAPlayerRuntimeStatSet& Stats)
{
	if (!LowHealthOverlay) return;
	
	const float Percent = Stats.MaxHealth > 0.f ? Stats.CurrentHealth / Stats.MaxHealth : 0.f;
	
	const float StartThreshold = 0.4f;
	const float MaxOpacity = 0.75f;

	float Alpha = 0.f;

	if (Percent < StartThreshold)
	{
		const float Normalized = 1.f - (Percent / StartThreshold);
		Alpha = FMath::Clamp(Normalized, 0.f, 1.f) * MaxOpacity;
	}

	LowHealthOverlay->SetOpacity(Alpha);
}

void UMA_PlayerHUD::UpdateDodgeSkillIcon()
{
	if (!DodgeSkillIconImage)
	{
		return;
	}

	if (!DodgeComponent)
	{
		DodgeSkillIconImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const TSoftObjectPtr<UTexture2D> Icon = DodgeComponent->GetCurrentSkillIcon();
	if (Icon.IsNull())
	{
		DodgeSkillIconImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (UTexture2D* Texture = Icon.LoadSynchronous())
	{
		DodgeSkillIconImage->SetBrushFromTexture(Texture, true);
		DodgeSkillIconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		return;
	}

	DodgeSkillIconImage->SetVisibility(ESlateVisibility::Collapsed);
}

void UMA_PlayerHUD::UpdateDodgeCooldownDisplay()
{
	const float Remaining = DodgeComponent ? DodgeComponent->GetRemainingCooldown() : 0.f;
	const float Percent = DodgeComponent ? DodgeComponent->GetCooldownPercent() : 0.f;

	if (DodgeCooldownProgressBar)
	{
		DodgeCooldownProgressBar->SetPercent(Percent);
	}

	if (!DodgeCooldownText)
	{
		return;
	}

	if (Remaining <= KINDA_SMALL_NUMBER)
	{
		DodgeCooldownText->SetText(FText::GetEmpty());
		DodgeCooldownText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	FNumberFormattingOptions FormatOptions;
	FormatOptions.MinimumFractionalDigits = 1;
	FormatOptions.MaximumFractionalDigits = 1;
	DodgeCooldownText->SetText(FText::AsNumber(Remaining, &FormatOptions));
	DodgeCooldownText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMA_PlayerHUD::UpdateActiveSkillSlots()
{
	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		UpdateActiveSkillSlot(SlotIndex);
	}
}

void UMA_PlayerHUD::UpdateActiveSkillSlot(int32 SlotIndex)
{
	UWidget* SlotRoot = GetActiveSkillSlotRoot(SlotIndex);
	if (SlotRoot)
	{
		SlotRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	UWidget* EmptyFrame = GetActiveSkillEmptyFrame(SlotIndex);
	if (EmptyFrame)
	{
		EmptyFrame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	UImage* IconImage = GetActiveSkillIconImage(SlotIndex);
	if (!IconImage)
	{
		return;
	}

	if (!ActiveSkillComponent || ActiveSkillComponent->IsSlotEmpty(SlotIndex))
	{
		IconImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const TSoftObjectPtr<UTexture2D> Icon = ActiveSkillComponent->GetSkillIcon(SlotIndex);
	if (Icon.IsNull())
	{
		IconImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (UTexture2D* Texture = Icon.LoadSynchronous())
	{
		IconImage->SetBrushFromTexture(Texture, true);
		IconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		return;
	}

	IconImage->SetVisibility(ESlateVisibility::Collapsed);
}

void UMA_PlayerHUD::UpdateActiveSkillCooldownDisplays()
{
	for (int32 SlotIndex = 0; SlotIndex < UMA_ActiveSkillComponent::ActiveSkillSlotCount; ++SlotIndex)
	{
		UpdateActiveSkillCooldownDisplay(SlotIndex);
	}
}

void UMA_PlayerHUD::UpdateActiveSkillCooldownDisplay(int32 SlotIndex)
{
	const float Remaining = ActiveSkillComponent ? ActiveSkillComponent->GetRemainingCooldown(SlotIndex) : 0.f;
	const float Percent = ActiveSkillComponent ? ActiveSkillComponent->GetCooldownPercent(SlotIndex) : 0.f;

	if (UProgressBar* ProgressBar = GetActiveSkillCooldownProgressBar(SlotIndex))
	{
		ProgressBar->SetPercent(Percent);
		ProgressBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	UTextBlock* CooldownText = GetActiveSkillCooldownText(SlotIndex);
	if (!CooldownText)
	{
		return;
	}

	if (Remaining <= KINDA_SMALL_NUMBER)
	{
		CooldownText->SetText(FText::GetEmpty());
		CooldownText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	FNumberFormattingOptions FormatOptions;
	FormatOptions.MinimumFractionalDigits = 1;
	FormatOptions.MaximumFractionalDigits = 1;
	CooldownText->SetText(FText::AsNumber(Remaining, &FormatOptions));
	CooldownText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

UWidget* UMA_PlayerHUD::GetActiveSkillSlotRoot(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ActiveSkill1SlotRoot;
	case 1:
		return ActiveSkill2SlotRoot;
	default:
		return nullptr;
	}
}

UImage* UMA_PlayerHUD::GetActiveSkillIconImage(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ActiveSkill1IconImage;
	case 1:
		return ActiveSkill2IconImage;
	default:
		return nullptr;
	}
}

UWidget* UMA_PlayerHUD::GetActiveSkillEmptyFrame(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ActiveSkill1EmptyFrame;
	case 1:
		return ActiveSkill2EmptyFrame;
	default:
		return nullptr;
	}
}

UProgressBar* UMA_PlayerHUD::GetActiveSkillCooldownProgressBar(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ActiveSkill1CooldownProgressBar;
	case 1:
		return ActiveSkill2CooldownProgressBar;
	default:
		return nullptr;
	}
}

UTextBlock* UMA_PlayerHUD::GetActiveSkillCooldownText(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ActiveSkill1CooldownText;
	case 1:
		return ActiveSkill2CooldownText;
	default:
		return nullptr;
	}
}

void UMA_PlayerHUD::UpdateDodgeReadyImpact(float DeltaTime)
{
	if (!DodgeSkillIconImage)
	{
		bWaitingForDodgeReadyImpact = false;
		bDodgeReadyImpactPlaying = false;
		return;
	}

	const float Remaining = DodgeComponent ? DodgeComponent->GetRemainingCooldown() : 0.f;
	if (bWaitingForDodgeReadyImpact && Remaining <= KINDA_SMALL_NUMBER)
	{
		bWaitingForDodgeReadyImpact = false;
		StartDodgeReadyImpact();
	}

	if (!bDodgeReadyImpactPlaying)
	{
		return;
	}

	if (DodgeReadyImpactDuration <= KINDA_SMALL_NUMBER)
	{
		FinishDodgeReadyImpact();
		return;
	}

	DodgeReadyImpactElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(DodgeReadyImpactElapsed / DodgeReadyImpactDuration, 0.f, 1.f);
	const float Pulse = FMath::Pow(1.f - Alpha, DodgeReadyImpactEasePower);
	const float Scale = FMath::Lerp(1.f, FMath::Max(1.f, DodgeReadyImpactScale), Pulse);
	DodgeSkillIconImage->SetRenderScale(DodgeReadyImpactBaseScale * Scale);

	if (Alpha >= 1.f)
	{
		FinishDodgeReadyImpact();
	}
}

void UMA_PlayerHUD::StartDodgeReadyImpact()
{
	if (!DodgeSkillIconImage || DodgeReadyImpactDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	DodgeReadyImpactBaseScale = DodgeSkillIconImage->GetRenderTransform().Scale;
	if (DodgeReadyImpactBaseScale.IsNearlyZero())
	{
		DodgeReadyImpactBaseScale = FVector2D(1.f, 1.f);
	}

	DodgeReadyImpactElapsed = 0.f;
	bDodgeReadyImpactPlaying = true;
	DodgeSkillIconImage->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	DodgeSkillIconImage->SetRenderScale(DodgeReadyImpactBaseScale * FMath::Max(1.f, DodgeReadyImpactScale));
}

void UMA_PlayerHUD::FinishDodgeReadyImpact()
{
	if (DodgeSkillIconImage && bDodgeReadyImpactPlaying)
	{
		DodgeSkillIconImage->SetRenderScale(DodgeReadyImpactBaseScale);
	}

	bDodgeReadyImpactPlaying = false;
	DodgeReadyImpactElapsed = 0.f;
}

void UMA_PlayerHUD::UpdateActiveSkillReadyImpacts(float DeltaTime)
{
	for (int32 SlotIndex = 0; SlotIndex < 2; ++SlotIndex)
	{
		UpdateActiveSkillReadyImpact(SlotIndex, DeltaTime);
	}
}

void UMA_PlayerHUD::UpdateActiveSkillReadyImpact(int32 SlotIndex, float DeltaTime)
{
	if (SlotIndex < 0 || SlotIndex >= 2)
	{
		return;
	}

	UImage* IconImage = GetActiveSkillIconImage(SlotIndex);
	if (!IconImage)
	{
		bWaitingForActiveSkillReadyImpact[SlotIndex] = false;
		bActiveSkillReadyImpactPlaying[SlotIndex] = false;
		return;
	}

	const float Remaining = ActiveSkillComponent ? ActiveSkillComponent->GetRemainingCooldown(SlotIndex) : 0.f;
	if (bWaitingForActiveSkillReadyImpact[SlotIndex] && Remaining <= KINDA_SMALL_NUMBER)
	{
		bWaitingForActiveSkillReadyImpact[SlotIndex] = false;
		StartActiveSkillReadyImpact(SlotIndex);
	}

	if (!bActiveSkillReadyImpactPlaying[SlotIndex])
	{
		return;
	}

	if (DodgeReadyImpactDuration <= KINDA_SMALL_NUMBER)
	{
		FinishActiveSkillReadyImpact(SlotIndex);
		return;
	}

	ActiveSkillReadyImpactElapsed[SlotIndex] += DeltaTime;
	const float Alpha = FMath::Clamp(ActiveSkillReadyImpactElapsed[SlotIndex] / DodgeReadyImpactDuration, 0.f, 1.f);
	const float Pulse = FMath::Pow(1.f - Alpha, DodgeReadyImpactEasePower);
	const float Scale = FMath::Lerp(1.f, FMath::Max(1.f, DodgeReadyImpactScale), Pulse);
	IconImage->SetRenderScale(ActiveSkillReadyImpactBaseScale[SlotIndex] * Scale);

	if (Alpha >= 1.f)
	{
		FinishActiveSkillReadyImpact(SlotIndex);
	}
}

void UMA_PlayerHUD::StartActiveSkillReadyImpact(int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= 2 || DodgeReadyImpactDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UImage* IconImage = GetActiveSkillIconImage(SlotIndex);
	if (!IconImage || IconImage->GetVisibility() == ESlateVisibility::Collapsed)
	{
		return;
	}

	ActiveSkillReadyImpactBaseScale[SlotIndex] = IconImage->GetRenderTransform().Scale;
	if (ActiveSkillReadyImpactBaseScale[SlotIndex].IsNearlyZero())
	{
		ActiveSkillReadyImpactBaseScale[SlotIndex] = FVector2D(1.f, 1.f);
	}

	ActiveSkillReadyImpactElapsed[SlotIndex] = 0.f;
	bActiveSkillReadyImpactPlaying[SlotIndex] = true;
	IconImage->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	IconImage->SetRenderScale(ActiveSkillReadyImpactBaseScale[SlotIndex] * FMath::Max(1.f, DodgeReadyImpactScale));
}

void UMA_PlayerHUD::FinishActiveSkillReadyImpact(int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= 2)
	{
		return;
	}

	if (UImage* IconImage = GetActiveSkillIconImage(SlotIndex))
	{
		if (bActiveSkillReadyImpactPlaying[SlotIndex])
		{
			IconImage->SetRenderScale(ActiveSkillReadyImpactBaseScale[SlotIndex]);
		}
	}

	bActiveSkillReadyImpactPlaying[SlotIndex] = false;
	ActiveSkillReadyImpactElapsed[SlotIndex] = 0.f;
}

void UMA_PlayerHUD::FinishActiveSkillReadyImpacts()
{
	for (int32 SlotIndex = 0; SlotIndex < 2; ++SlotIndex)
	{
		FinishActiveSkillReadyImpact(SlotIndex);
		bWaitingForActiveSkillReadyImpact[SlotIndex] = false;
	}
}

void UMA_PlayerHUD::UpdateComboVisual(float DeltaTime)
{
	if (bComboFadeOutPlaying)
	{
		if (ComboFadeOutDuration <= KINDA_SMALL_NUMBER)
		{
			FinishComboFadeOut();
			return;
		}

		ComboFadeOutElapsed += DeltaTime;
		const float Alpha = FMath::Clamp(ComboFadeOutElapsed / ComboFadeOutDuration, 0.f, 1.f);
		SetComboOpacity(FMath::Lerp(ComboFadeOutStartOpacity, 0.f, Alpha));

		if (Alpha >= 1.f)
		{
			FinishComboFadeOut();
		}
		return;
	}

	if (CurrentComboCount <= 0)
	{
		return;
	}

	if (ComboComponent)
	{
		const float ResetDelay = ComboComponent->GetCurrentResetDelay();
		const float Remaining = ComboComponent->GetRemainingResetTime();
		const float TimeAlpha = ResetDelay > KINDA_SMALL_NUMBER
			? FMath::Clamp(Remaining / ResetDelay, 0.f, 1.f)
			: 1.f;
		const float FadeAlpha = FMath::Clamp(TimeAlpha / 0.5f, 0.f, 1.f);
		const float Opacity = FMath::Lerp(FMath::Clamp(ComboMinOpacityNearExpire, 0.f, 1.f), 1.f, FadeAlpha);
		SetComboOpacity(Opacity);
	}

	if (!bComboImpactPlaying)
	{
		return;
	}

	if (ComboImpactDuration <= KINDA_SMALL_NUMBER)
	{
		FinishComboImpact();
		return;
	}

	ComboImpactElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(ComboImpactElapsed / ComboImpactDuration, 0.f, 1.f);
	const float EasedAlpha = FMath::InterpEaseOut(0.f, 1.f, Alpha, ComboImpactEasePower);
	const float FontSize = FMath::Lerp(ComboImpactStartFontSize, ComboBaseFontSize, EasedAlpha);
	ApplyComboFontSize(FontSize);

	if (Alpha >= 1.f)
	{
		FinishComboImpact();
	}
}

void UMA_PlayerHUD::StartComboImpact(int32 ComboCount)
{
	ComboBaseFontSize = CalculateComboBaseFontSize(ComboCount);
	ComboImpactStartFontSize = ComboBaseFontSize * FMath::Max(1.f, ComboImpactFontMultiplier);
	ComboImpactElapsed = 0.f;

	if (ComboImpactDuration <= KINDA_SMALL_NUMBER)
	{
		bComboImpactPlaying = false;
		ApplyComboFontSize(ComboBaseFontSize);
		return;
	}

	bComboImpactPlaying = true;
	ApplyComboFontSize(ComboImpactStartFontSize);
}

void UMA_PlayerHUD::FinishComboImpact()
{
	bComboImpactPlaying = false;
	ComboImpactElapsed = 0.f;
	ApplyComboFontSize(ComboBaseFontSize);
}

void UMA_PlayerHUD::StartComboFadeOut()
{
	CurrentComboCount = 0;
	bComboFadeOutPlaying = true;
	ComboFadeOutElapsed = 0.f;
	ComboFadeOutStartOpacity = GetComboCurrentOpacity();

	if (ComboRoot)
	{
		ComboRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	if (ComboText)
	{
		ComboText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (ComboFadeOutDuration <= KINDA_SMALL_NUMBER || ComboFadeOutStartOpacity <= KINDA_SMALL_NUMBER)
	{
		FinishComboFadeOut();
	}
}

void UMA_PlayerHUD::FinishComboFadeOut()
{
	bComboFadeOutPlaying = false;
	ComboFadeOutElapsed = 0.f;
	ComboFadeOutStartOpacity = 1.f;
	SetComboOpacity(1.f);

	if (ComboRoot)
	{
		ComboRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ComboText)
	{
		ComboText->SetText(FText::GetEmpty());
		ComboText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

float UMA_PlayerHUD::GetComboCurrentOpacity() const
{
	if (ComboRoot)
	{
		return ComboRoot->GetRenderOpacity();
	}
	if (ComboText)
	{
		return ComboText->GetRenderOpacity();
	}
	return 1.f;
}

void UMA_PlayerHUD::SetComboOpacity(float Opacity)
{
	const float ClampedOpacity = FMath::Clamp(Opacity, 0.f, 1.f);
	if (ComboRoot)
	{
		ComboRoot->SetRenderOpacity(ClampedOpacity);
	}
	else if (ComboText)
	{
		ComboText->SetRenderOpacity(ClampedOpacity);
	}
}

void UMA_PlayerHUD::ApplyComboFontSize(float FontSize)
{
	if (!ComboText)
	{
		return;
	}

	FSlateFontInfo FontInfo = ComboText->GetFont();
	FontInfo.Size = FMath::Max(1, FMath::RoundToInt(FontSize));
	ComboText->SetFont(FontInfo);
}

float UMA_PlayerHUD::CalculateComboBaseFontSize(int32 ComboCount) const
{
	const int32 MinFontSize = FMath::Max(1, FMath::Min(ComboMinFontSize, ComboMaxFontSize));
	const int32 MaxFontSize = FMath::Max(MinFontSize, FMath::Max(ComboMinFontSize, ComboMaxFontSize));
	const float ScaleCap = FMath::Max(1.f, static_cast<float>(ComboFontScaleComboCap));
	const float ComboAlpha = FMath::Clamp(static_cast<float>(FMath::Max(0, ComboCount)) / ScaleCap, 0.f, 1.f);
	return FMath::Lerp(static_cast<float>(MinFontSize), static_cast<float>(MaxFontSize), ComboAlpha);
}
