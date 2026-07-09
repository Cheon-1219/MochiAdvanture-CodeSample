// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_PlayerHUD.generated.h"

class UImage;
class UCanvasPanel;
class USizeBox;
class UTextBlock;
class UWidget;
class UWrapBox;
struct FMAPlayerRuntimeStatSet;
struct FRunState;
class UProgressBar;
class AMA_CharacterBase;
class UMA_RunSubsystem;
class UMA_BoostOverlayWidget;
class UMA_ComboComponent;
class UMA_DodgeComponent;
class UMA_DodgeSkill;
class UMA_ActiveSkill;
class UMA_ActiveSkillComponent;
class UMA_PortalGlowIndicatorWidget;
class AMA_RunGameMode;
class AMA_RoomExitPortal;
class AMA_AICharacterBase;
class AActor;

USTRUCT()
struct FMAHUDTrackedAIIndicator
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AMA_AICharacterBase> AI;

	UPROPERTY()
	TObjectPtr<UMA_PortalGlowIndicatorWidget> Widget;

	float CurrentOpacity = 0.f;
};
/**
 *
 */
UCLASS()
class MOCHIADVANTURE_API UMA_PlayerHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void InitializeHUD(AMA_CharacterBase* InOwnerCharacter);

	UFUNCTION(BlueprintCallable, Category = "Boost Overlay")
	void PlayBoostOverlay(FName EffectKey, TSubclassOf<UMA_BoostOverlayWidget> OverlayWidgetClass, FLinearColor Color, float Intensity, bool bRefresh);

	UFUNCTION(BlueprintCallable, Category = "Boost Overlay")
	void StopBoostOverlay(FName EffectKey);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	/** 잔상 체력바. HealthBar 뒤에 배치, 천천히 따라옴. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> DelayedHealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> LowHealthOverlay;

	/** 메인 체력바가 목표값을 따라가는 속도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar")
	float InterpSpeed = 8.f;

	/** 잔상 바가 메인 바를 따라잡는 속도. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar")
	float DrainSpeed = 1.5f;

	/** MaxHealth에 곱해 체력바 SizeBox의 폭을 계산한다. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar", meta = (ClampMin = "0.0"))
	float HealthBarWidthMultiplier = 5.f;

	UFUNCTION()
	void HandleRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats);

	UFUNCTION()
	void HandleSoulCountChanged(int32 NewSoulCount);

	UFUNCTION()
	void HandleExperienceChanged(int32 NewLevel, int32 CurrentExperience, int32 RequiredExperience, bool bIsMaxLevel);

	UFUNCTION()
	void HandleLevelUpStatPointsChanged(int32 NewUnspentStatPoints);

	UFUNCTION()
	void HandleRoomEntered(const FRunState& NewRunState);

	UFUNCTION()
	void HandleRoomsClearedChanged(int32 NewRoomsCleared);

	UFUNCTION()
	void HandleCurseStackChanged(int32 NewCurseStack);

	UFUNCTION()
	void HandleRewardCollected(const FMA_RewardItemInfo& RewardInfo);

	UFUNCTION()
	void HandleOriginChanged(EMA_OriginType OriginType, const FMA_RewardItemInfo& OriginRewardInfo);

	UFUNCTION()
	void HandleDodgeSkillChanged(UMA_DodgeSkill* NewDodgeSkill);

	UFUNCTION()
	void HandleDodgeCooldownStarted(float CooldownDuration, float ReadyTime);

	UFUNCTION()
	void HandleActiveSkillSlotChanged(int32 SlotIndex, UMA_ActiveSkill* NewActiveSkill);

	UFUNCTION()
	void HandleActiveSkillCooldownStarted(int32 SlotIndex, float CooldownDuration, float ReadyTime);

	UFUNCTION()
	void HandleComboChanged(int32 ComboCount, float StatScale);

	UFUNCTION()
	void HandleExitPortalsUnlocked();

	UFUNCTION()
	void HandleEnemyRegistered(AActor* Enemy);

	UFUNCTION()
	void HandleEnemyUnregistered(AActor* Enemy);

	UFUNCTION()
	void HandleRoomTransitionStarted(FName NextLevelName);

	void HandleBoostOverlayFinished(UMA_BoostOverlayWidget* FinishedWidget);

	/** 수령한 보상 아이콘을 채워나가는 WrapBox. UMG에서 "RewardIconBox" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> RewardIconBox;

	/** 태생 아이콘을 표시하는 Image. UMG에서 "OriginIconImage" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> OriginIconImage;

	/** HealthBar, DelayedHealthBar, 테두리 이미지를 함께 감싸는 SizeBox. MaxHealth 기반으로 WidthOverride를 갱신한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> SB_HealthBarRoot;

	/** HealthBar를 감싸는 SizeBox. SB_HealthBarRoot가 없을 때 호환용으로 WidthOverride를 갱신한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> SB_HealthBar;

	/** DelayedHealthBar를 감싸는 SizeBox. SB_HealthBarRoot가 없을 때 호환용으로 WidthOverride를 갱신한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> SB_DelayedHealthBar;

	/** 현재 Dodge 스킬 아이콘. UMG에서 "DodgeSkillIconImage" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> DodgeSkillIconImage;

	/** Dodge 쿨타임 진행도. 1이면 막 사용, 0이면 사용 가능. UMG에서 "DodgeCooldownProgressBar" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> DodgeCooldownProgressBar;

	/** Dodge 남은 쿨타임 텍스트. 소수점 첫째 자리까지 표시. UMG에서 "DodgeCooldownText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DodgeCooldownText;

	/** ActiveSkill 1번 슬롯 전체 Root. 없으면 개별 위젯만 갱신한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ActiveSkill1SlotRoot;

	/** ActiveSkill 2번 슬롯 전체 Root. 없으면 개별 위젯만 갱신한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ActiveSkill2SlotRoot;

	/** ActiveSkill 1번 아이콘. Skill의 IconImage가 표시된다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ActiveSkill1IconImage;

	/** ActiveSkill 2번 아이콘. Skill의 IconImage가 표시된다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ActiveSkill2IconImage;

	/** ActiveSkill 1번 빈 슬롯 프레임. 스킬이 없어도 보이도록 유지한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ActiveSkill1EmptyFrame;

	/** ActiveSkill 2번 빈 슬롯 프레임. 스킬이 없어도 보이도록 유지한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ActiveSkill2EmptyFrame;

	/** ActiveSkill 1번 쿨타임 진행도. 1이면 막 사용, 0이면 사용 가능. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ActiveSkill1CooldownProgressBar;

	/** ActiveSkill 2번 쿨타임 진행도. 1이면 막 사용, 0이면 사용 가능. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ActiveSkill2CooldownProgressBar;

	/** ActiveSkill 1번 남은 쿨타임 텍스트. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActiveSkill1CooldownText;

	/** ActiveSkill 2번 남은 쿨타임 텍스트. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActiveSkill2CooldownText;

	/** Combo 표시 전체 Root. UMG에서 "ComboRoot" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ComboRoot;

	/** 현재 Combo 숫자 텍스트. UMG에서 "ComboText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ComboText;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Font", meta = (ClampMin = "1"))
	int32 ComboMinFontSize = 42;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Font", meta = (ClampMin = "1"))
	int32 ComboMaxFontSize = 72;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Font", meta = (ClampMin = "1"))
	int32 ComboFontScaleComboCap = 100;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Impact", meta = (ClampMin = "0.0"))
	float ComboImpactDuration = 0.18f;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Impact", meta = (ClampMin = "1.0"))
	float ComboImpactFontMultiplier = 1.24f;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Impact", meta = (ClampMin = "0.1"))
	float ComboImpactEasePower = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Fade", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ComboMinOpacityNearExpire = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combo|Fade", meta = (ClampMin = "0.0"))
	float ComboFadeOutDuration = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Ready Impact", meta = (ClampMin = "0.0"))
	float DodgeReadyImpactDuration = 0.18f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Ready Impact", meta = (ClampMin = "1.0"))
	float DodgeReadyImpactScale = 1.18f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge|Ready Impact", meta = (ClampMin = "0.1"))
	float DodgeReadyImpactEasePower = 2.f;

	/** 아이콘 하나의 크기 (px). */
	UPROPERTY(EditDefaultsOnly, Category = "Reward")
	FVector2D RewardIconSize = FVector2D(48.f, 48.f);

	/** 아직 태생이 없을 때 OriginIconImage에 표시할 아이콘. 비어 있으면 BP 기본 브러시를 유지한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Origin")
	TSoftObjectPtr<UTexture2D> NoOriginIcon;

	/** 같은 Boost 오버레이 갱신 연출을 너무 짧은 간격으로 반복 재생하지 않기 위한 최소 간격(초). */
	UPROPERTY(EditDefaultsOnly, Category = "Boost Overlay", meta = (ClampMin = "0.0", ToolTip = "같은 Boost 오버레이 갱신 연출을 너무 짧은 간격으로 반복 재생하지 않기 위한 최소 간격(초)입니다."))
	float BoostOverlayMinPulseInterval = 0.08f;

	/** ExitPortal 방향 글로우를 배치할 CanvasPanel. UMG에서 "PortalGlowLayer" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> PortalGlowLayer;

	/** ExitPortal 방향 글로우 위젯 클래스. */
	UPROPERTY(EditDefaultsOnly, Category = "Portal Glow")
	TSubclassOf<UMA_PortalGlowIndicatorWidget> PortalGlowIndicatorClass;

	/** RoomType과 무관하게 사용할 기본 포탈 글로우 색상. PortalLightColor가 있으면 그 색상을 우선 사용한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Portal Glow")
	FLinearColor PortalGlowFallbackColor = FLinearColor(0.45f, 0.75f, 1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Portal Glow", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PortalGlowOpacity = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Portal Glow", meta = (ClampMin = "0.0"))
	float PortalGlowViewportPadding = 48.f;

	/** AI 방향 표시를 배치할 CanvasPanel. 비어 있으면 PortalGlowLayer를 재사용한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> AIIndicatorLayer;

	/** AI 화면 밖 방향 표시 위젯 클래스. */
	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator")
	TSubclassOf<UMA_PortalGlowIndicatorWidget> AIIndicatorWidgetClass;

	/** AI 방향 표시가 화면 가장자리에서 떨어질 픽셀 여백. */
	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator", meta = (ClampMin = "0.0"))
	float AIIndicatorViewportPadding = 48.f;

	/** 모든 AI 방향 표시에 사용할 색상. */
	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator")
	FLinearColor AIIndicatorColor = FLinearColor(1.f, 0.18f, 0.08f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AIIndicatorOpacity = 0.9f;

	/** AI가 화면 안으로 들어왔을 때 Alpha를 0으로 낮추는 시간. */
	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator", meta = (ClampMin = "0.0", Units = "s"))
	float AIIndicatorFadeDuration = 0.25f;

	/** AI 액터 위치에서 인디케이터 투영 기준 위치까지 더할 월드 오프셋. */
	UPROPERTY(EditDefaultsOnly, Category = "AI Indicator")
	FVector AIIndicatorWorldOffset = FVector(0.f, 0.f, 80.f);

	void UpdateHealthBar(const FMAPlayerRuntimeStatSet& Stats);
	void UpdateHealthBarWidth(float MaxHealth);
	void UpdateLowHealthOverlay(const FMAPlayerRuntimeStatSet& Stats);
	void UpdateDodgeSkillIcon();
	void UpdateDodgeCooldownDisplay();
	void UpdateDodgeReadyImpact(float DeltaTime);
	void StartDodgeReadyImpact();
	void FinishDodgeReadyImpact();
	void UpdateActiveSkillSlots();
	void UpdateActiveSkillSlot(int32 SlotIndex);
	void UpdateActiveSkillCooldownDisplays();
	void UpdateActiveSkillCooldownDisplay(int32 SlotIndex);
	void UpdateActiveSkillReadyImpacts(float DeltaTime);
	void UpdateActiveSkillReadyImpact(int32 SlotIndex, float DeltaTime);
	void StartActiveSkillReadyImpact(int32 SlotIndex);
	void FinishActiveSkillReadyImpact(int32 SlotIndex);
	void FinishActiveSkillReadyImpacts();
	UWidget* GetActiveSkillSlotRoot(int32 SlotIndex) const;
	UImage* GetActiveSkillIconImage(int32 SlotIndex) const;
	UWidget* GetActiveSkillEmptyFrame(int32 SlotIndex) const;
	UProgressBar* GetActiveSkillCooldownProgressBar(int32 SlotIndex) const;
	UTextBlock* GetActiveSkillCooldownText(int32 SlotIndex) const;
	void UpdateComboVisual(float DeltaTime);
	void StartComboImpact(int32 ComboCount);
	void FinishComboImpact();
	void StartComboFadeOut();
	void FinishComboFadeOut();
	float GetComboCurrentOpacity() const;
	void SetComboOpacity(float Opacity);
	void ApplyComboFontSize(float FontSize);
	float CalculateComboBaseFontSize(int32 ComboCount) const;
	void RefreshTrackedExitPortal();
	void UpdatePortalGlowIndicator();
	void HidePortalGlowIndicator();
	void TrackAIIndicator(AMA_AICharacterBase* AI);
	void UntrackAIIndicator(AMA_AICharacterBase* AI);
	void ClearAIIndicators();
	void UpdateAIIndicators(float DeltaTime);
	bool GetAIIndicatorScreenPosition(AMA_AICharacterBase* AI, FVector2D& OutScreenPosition, bool& bOutInsideViewport) const;
	UCanvasPanel* GetAIIndicatorLayer() const;
	void RefreshRunRewardCountText() const;
	void ApplyOriginIconToImage(UImage* TargetImage, EMA_OriginType OriginType, const FMA_RewardItemInfo& OriginRewardInfo);
	void UpdateExperienceDisplay(int32 NewLevel, int32 CurrentExperience, int32 RequiredExperience, bool bIsMaxLevel);
	void UpdateLevelUpStatPrompt(int32 UnspentStatPoints);

	/** Soul 수량 텍스트. UMG에서 "SoulCountText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCountText;

	/** 경험치 진행도. UMG에서 "ExperienceProgressBar" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ExperienceProgressBar;

	/** 경험치 텍스트. UMG에서 "ExperienceText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ExperienceText;

	/** 플레이어 레벨 텍스트. UMG에서 "LevelText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	/** 사용하지 않은 레벨업 Stat Point가 있을 때 표시할 고정 문구. */
	UPROPERTY(EditDefaultsOnly, Category = "Level Up Stat")
	FText LevelUpStatPromptMessage = NSLOCTEXT("MA_PlayerHUD", "LevelUpStatPromptMessage", "스탯 강화 가능");

	/** 사용하지 않은 레벨업 Stat Point가 있을 때 표시하는 안내 텍스트. UMG에서 "LevelUpStatPromptText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelUpStatPromptText;

	/** 현재 체력 텍스트. UMG에서 "CurrentHealthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentHealthText;

	/** 최대 체력 텍스트. UMG에서 "MaxHealthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthText;

	/** 현재 Depth 텍스트. UMG에서 "DepthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DepthText;

	/** 상단 런 상태 바의 현재 층 텍스트. UMG에서 "RunDepthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunDepthText;

	/** 상단 런 상태 바의 Soul 텍스트. UMG에서 "RunSoulText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunSoulText;

	/** 상단 런 상태 바의 저주 스택 텍스트. UMG에서 "RunCurseText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunCurseText;

	/** 상단 런 상태 바의 클리어한 방 수 텍스트. UMG에서 "RunRoomsClearedText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunRoomsClearedText;

	/** 상단 런 상태 바의 수령 보상 수 텍스트. UMG에서 "RunRewardCountText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RunRewardCountText;

	/** 상단 런 상태 바의 태생/캐릭터 아이콘. UMG에서 "RunOriginIconImage" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RunOriginIconImage;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UMA_DodgeComponent> DodgeComponent;

	UPROPERTY()
	TObjectPtr<UMA_ActiveSkillComponent> ActiveSkillComponent;

	UPROPERTY()
	TObjectPtr<UMA_ComboComponent> ComboComponent;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;

	UPROPERTY()
	TObjectPtr<AMA_RunGameMode> RunGameMode;

private:
	float TargetPercent   = 1.f;
	float DisplayPercent  = 1.f;
	float DelayedPercent  = 1.f;
	bool bWaitingForDodgeReadyImpact = false;
	bool bDodgeReadyImpactPlaying = false;
	float DodgeReadyImpactElapsed = 0.f;
	FVector2D DodgeReadyImpactBaseScale = FVector2D(1.f, 1.f);
	bool bWaitingForActiveSkillReadyImpact[2] = { false, false };
	bool bActiveSkillReadyImpactPlaying[2] = { false, false };
	float ActiveSkillReadyImpactElapsed[2] = { 0.f, 0.f };
	FVector2D ActiveSkillReadyImpactBaseScale[2] = { FVector2D(1.f, 1.f), FVector2D(1.f, 1.f) };
	bool bComboImpactPlaying = false;
	float ComboImpactElapsed = 0.f;
	float ComboBaseFontSize = 42.f;
	float ComboImpactStartFontSize = 42.f;
	int32 CurrentComboCount = 0;
	bool bComboFadeOutPlaying = false;
	float ComboFadeOutElapsed = 0.f;
	float ComboFadeOutStartOpacity = 1.f;

	UPROPERTY()
	TMap<FName, TObjectPtr<UMA_BoostOverlayWidget>> ActiveBoostOverlayWidgets;

	UPROPERTY()
	TObjectPtr<UMA_PortalGlowIndicatorWidget> PortalGlowIndicator;

	UPROPERTY()
	TArray<FMAHUDTrackedAIIndicator> TrackedAIIndicators;

	TWeakObjectPtr<AMA_RoomExitPortal> TrackedExitPortal;

	TMap<FName, float> LastBoostOverlayPulseTimes;
};
