#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Run/MA_RunMapTypes.h"
#include "MA_RunMapLineLayerWidget.generated.h"

UCLASS()
class MOCHIADVANTURE_API UMA_RunMapLineLayerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetLineData(
		const FMA_RunMapData& InMapData,
		const TMap<int32, FVector2D>& InNodeCenters,
		float InLineThickness,
		FLinearColor InLockedLineColor,
		FLinearColor InReachableLineColor,
		FLinearColor InClearedLineColor);

	UFUNCTION(BlueprintCallable, Category = "Run Map|Line")
	void SetSelectionFocus(int32 InSelectedNodeID);

	UFUNCTION(BlueprintCallable, Category = "Run Map|Line")
	void ClearSelectionFocus();

	UFUNCTION(BlueprintCallable, Category = "Run Map|Line")
	void SetExitAnimationProgress(float InProgress);

protected:
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

private:
	const FMA_RunMapNode* FindNode(int32 NodeID) const;
	bool IsFocusedLine(const FMA_RunMapNode& FromNode, int32 ToNodeID) const;

	FMA_RunMapData CachedMapData;
	TMap<int32, FVector2D> CachedNodeCenters;
	float LineThickness = 4.f;
	FLinearColor LockedLineColor = FLinearColor(0.22f, 0.22f, 0.22f, 0.8f);
	FLinearColor ReachableLineColor = FLinearColor(0.95f, 0.78f, 0.28f, 1.f);
	FLinearColor ClearedLineColor = FLinearColor(0.42f, 0.74f, 0.42f, 1.f);
	int32 SelectedNodeID = INDEX_NONE;
	float ExitAnimationProgress = 0.f;
	float UnfocusedLineOpacityMultiplier = 0.28f;
	float FocusedLineOpacityMultiplier = 1.f;
	float FocusedLineThicknessMultiplier = 1.15f;
	float MinExitThicknessMultiplier = 0.18f;
};
