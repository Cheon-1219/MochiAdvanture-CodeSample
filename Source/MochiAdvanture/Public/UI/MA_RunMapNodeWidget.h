#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Run/MA_RunMapTypes.h"
#include "Styling/SlateBrush.h"
#include "MA_RunMapNodeWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class USoundBase;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunMapNodeClicked, int32, NodeID);

UCLASS()
class MOCHIADVANTURE_API UMA_RunMapNodeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Run Map")
	void InitializeMapNode(const FMA_RunMapNode& InNode, EMA_RunMapNodeState InState);

	UFUNCTION(BlueprintCallable, Category = "Run Map")
	void SetReadOnly(bool bInReadOnly);

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void PlayIntroAnimation(float StartDelay = 0.f);

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void PlaySelectionPulse();

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void SetDimmedForSelection(bool bInDimmed);

	UFUNCTION(BlueprintPure, Category = "Run Map")
	int32 GetNodeID() const { return Node.NodeID; }

	UPROPERTY(BlueprintAssignable, Category = "Run Map")
	FOnRunMapNodeClicked OnRunMapNodeClicked;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Run Map")
	void OnNodeStateUpdated(const FMA_RunMapNode& UpdatedNode, EMA_RunMapNodeState NewState);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NodeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> NodeBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomTypeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RoomTypeImage;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Icon")
	TMap<ERoomType, FSlateBrush> RoomTypeIconBrushes;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor LockedColor = FLinearColor(0.12f, 0.12f, 0.12f, 0.85f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor ReachableColor = FLinearColor(0.95f, 0.78f, 0.28f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor VisitedColor = FLinearColor(0.38f, 0.48f, 0.72f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor CurrentColor = FLinearColor(0.30f, 0.82f, 0.95f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor ClearedColor = FLinearColor(0.42f, 0.74f, 0.42f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Color")
	FLinearColor BossColor = FLinearColor(0.85f, 0.18f, 0.16f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction")
	bool bUseTransparentButtonStyle = true;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.1"))
	float HoverScale = 1.08f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.1"))
	float PressedScale = 0.94f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.0"))
	float VisualInterpSpeed = 16.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InactiveColorMultiplier = 0.62f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.0"))
	float HoverColorMultiplier = 1.18f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Interaction", meta = (ClampMin = "0.0"))
	float PressedColorMultiplier = 0.88f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|SFX")
	TObjectPtr<USoundBase> HoverSound;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|SFX")
	TObjectPtr<USoundBase> PressedSound;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|SFX")
	TObjectPtr<USoundBase> ClickSound;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|SFX", meta = (ClampMin = "0.0"))
	float SFXVolumeMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|SFX", meta = (ClampMin = "0.01"))
	float SFXPitchMultiplier = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.01"))
	float IntroDuration = 0.26f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.0"))
	float IntroOffsetY = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.1"))
	float IntroStartScale = 0.86f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.1"))
	float IntroOvershootScale = 1.04f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.01"))
	float SelectionPulseDuration = 0.22f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.1"))
	float SelectionPulseScale = 1.16f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SelectionDimOpacity = 0.35f;

private:
	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonUnhovered();

	UFUNCTION()
	void HandleButtonPressed();

	UFUNCTION()
	void HandleButtonReleased();

	void ApplyTransparentButtonStyle() const;
	void PlayButtonSound(USoundBase* Sound) const;
	void CacheBaseRenderScaleIfNeeded();
	void ApplyInteractionVisuals(float InDeltaTime);
	void ApplyInteractionVisualsImmediate();
	void UpdateAnimationState(float InDeltaTime);
	float ResolveIntroAlpha() const;
	float ResolveIntroScaleMultiplier() const;
	float ResolveIntroOffsetY() const;
	float ResolvePulseScaleMultiplier() const;
	FLinearColor ResolveTargetColor() const;
	FLinearColor ResolveTargetContentColor() const;
	FLinearColor ResolveStateColor(EMA_RunMapNodeState State) const;
	bool IsNodeInteractable() const;

	FMA_RunMapNode Node;
	EMA_RunMapNodeState NodeState = EMA_RunMapNodeState::Locked;
	FVector2D BaseRenderScale = FVector2D(1.f, 1.f);
	FVector2D BaseRenderTranslation = FVector2D::ZeroVector;
	float CurrentScaleMultiplier = 1.f;
	float CurrentRenderOpacity = 1.f;
	FLinearColor CurrentBorderColor = FLinearColor::White;
	FLinearColor CurrentContentColor = FLinearColor::White;
	bool bIsHovered = false;
	bool bIsPressed = false;
	bool bHasCachedBaseRenderScale = false;
	bool bIntroAnimationPlaying = false;
	bool bSelectionPulsePlaying = false;
	bool bDimmedForSelection = false;
	bool bReadOnly = false;
	float IntroElapsedTime = 1.f;
	float SelectionPulseElapsedTime = 0.f;
};
