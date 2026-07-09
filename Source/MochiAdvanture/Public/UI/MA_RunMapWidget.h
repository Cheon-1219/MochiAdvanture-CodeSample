#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Run/MA_RunMapTypes.h"
#include "MA_RunMapWidget.generated.h"

class UCanvasPanel;
class USizeBox;
class UScrollBox;
class UTextBlock;
class AMA_CharacterBase;
class UMA_RunMapLineLayerWidget;
class UMA_RunMapNodeWidget;
class UMA_RunSubsystem;
struct FMAPlayerRuntimeStatSet;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRunMapNodeSelected, int32, NodeID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunMapExitAnimationFinished);

UCLASS()
class MOCHIADVANTURE_API UMA_RunMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Run Map")
	void InitializeRunMap();

	UFUNCTION(BlueprintCallable, Category = "Run Map")
	void RefreshRunMap();

	UFUNCTION(BlueprintCallable, Category = "Run Map")
	void SetReadOnly(bool bInReadOnly);

	UFUNCTION(BlueprintPure, Category = "Run Map")
	bool IsReadOnly() const { return bReadOnly; }

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void PlayIntroAnimation();

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void PlayExitAnimation();

	UFUNCTION(BlueprintCallable, Category = "Run Map|Animation")
	void PlaySelectionExitAnimation(int32 SelectedNodeID);

	UFUNCTION(BlueprintPure, Category = "Run Map|Animation")
	bool IsExitAnimationPlaying() const { return bExitAnimationPlaying; }

	UPROPERTY(BlueprintAssignable, Category = "Run Map")
	FOnRunMapNodeSelected OnRunMapNodeSelected;

	UPROPERTY(BlueprintAssignable, Category = "Run Map|Animation")
	FOnRunMapExitAnimationFinished OnRunMapExitAnimationFinished;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> MapCanvas;

	/** ScrollBox 안에서 MapCanvas가 충분한 DesiredSize를 갖도록 감싸는 SizeBox. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> MapCanvasSizeBox;

	/** 맵 전체를 세로로 스크롤하는 ScrollBox. BP에서 바인딩하면 초기 스크롤 위치와 설정을 보정한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> MapScrollBox;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map")
	TSubclassOf<UMA_RunMapNodeWidget> NodeWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Line")
	FLinearColor LockedLineColor = FLinearColor(0.22f, 0.22f, 0.22f, 0.8f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Line")
	FLinearColor ReachableLineColor = FLinearColor(0.95f, 0.78f, 0.28f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Line")
	FLinearColor ClearedLineColor = FLinearColor(0.42f, 0.74f, 0.42f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation")
	bool bEnableIntroAnimation = true;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.01"))
	float IntroFadeDuration = 0.22f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation")
	float IntroOffsetY = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.01"))
	float ExitFadeDuration = 0.24f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation")
	float ExitOffsetY = -12.f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.0"))
	float SelectionExitDelay = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.0"))
	float NodeIntroStagger = 0.025f;

	UPROPERTY(EditDefaultsOnly, Category = "Run Map|Animation", meta = (ClampMin = "0.0"))
	float NodeIntroMaxDelay = 0.32f;

	/** 현재 체력 텍스트. UMG에서 "CurrentHealthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentHealthText;

	/** 최대 체력 텍스트. UMG에서 "MaxHealthText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MaxHealthText;

	/** 현재 Soul 텍스트. UMG에서 "SoulCountText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SoulCountText;

	/** 표시용 Depth 텍스트. 내부 Depth는 0부터 시작하므로 UI에는 +1 해서 표시한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DepthText;

	/** 현재 저주 스택 텍스트. UMG에서 "CurseStackText" 이름으로 바인딩. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurseStackText;

private:
	UFUNCTION()
	void HandleRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats);

	UFUNCTION()
	void HandleSoulCountChanged(int32 NewSoulCount);

	UFUNCTION()
	void HandleCurseStackChanged(int32 NewCurseStack);

	UFUNCTION()
	void HandleNodeClicked(int32 NodeID);

	void BindOwnerCharacter();
	void RefreshInfoTexts();
	void UpdateHealthTexts(const FMAPlayerRuntimeStatSet& Stats);
	void UpdateSoulText(int32 SoulCount);
	void UpdateDepthText();
	void UpdateCurseStackText(int32 CurseStack);
	void RebuildNodes();
	EMA_RunMapNodeState ResolveNodeState(const FMA_RunMapNode& Node) const;
	FVector2D ToWidgetPosition(const FMA_RunMapNode& Node) const;
	float ResolveNodeIntroDelay(const FMA_RunMapNode& Node) const;
	int32 ResolveInitialScrollTargetNodeID() const;
	void RequestScrollToNode(int32 NodeID);
	void ApplyPendingScrollToNode();
	void CacheBaseRenderTransformIfNeeded();
	void ApplyRunMapAnimation(float InDeltaTime);
	void FinishExitAnimation();
	const FMA_RunMapNode* FindNode(int32 NodeID) const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;

	UPROPERTY()
	TArray<TObjectPtr<UMA_RunMapNodeWidget>> NodeWidgets;

	UPROPERTY()
	TObjectPtr<UMA_RunMapLineLayerWidget> LineLayerWidget;

	FMA_RunMapData CachedMapData;
	TMap<int32, FVector2D> NodeCenters;
	TMap<int32, TWeakObjectPtr<UMA_RunMapNodeWidget>> NodeWidgetsByID;
	FVector2D NodeWidgetSize = FVector2D(96.f, 96.f);
	FVector2D MapCanvasDesiredSize = FVector2D(1200.f, 2400.f);
	float CanvasPadding = 160.f;
	float LineThickness = 4.f;
	int32 PendingScrollTargetNodeID = INDEX_NONE;
	bool bPendingScrollToTarget = false;
	FVector2D BaseRenderTranslation = FVector2D::ZeroVector;
	float IntroElapsedTime = 0.f;
	float ExitElapsedTime = 0.f;
	bool bHasCachedBaseRenderTransform = false;
	bool bIntroAnimationPlaying = false;
	bool bExitAnimationPlaying = false;
	bool bReadOnly = false;
};
