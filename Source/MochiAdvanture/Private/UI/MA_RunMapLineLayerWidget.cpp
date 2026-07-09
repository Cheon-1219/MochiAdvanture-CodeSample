#include "UI/MA_RunMapLineLayerWidget.h"

#include "Rendering/DrawElements.h"

void UMA_RunMapLineLayerWidget::SetLineData(
	const FMA_RunMapData& InMapData,
	const TMap<int32, FVector2D>& InNodeCenters,
	float InLineThickness,
	FLinearColor InLockedLineColor,
	FLinearColor InReachableLineColor,
	FLinearColor InClearedLineColor)
{
	CachedMapData = InMapData;
	CachedNodeCenters = InNodeCenters;
	LineThickness = InLineThickness;
	LockedLineColor = InLockedLineColor;
	ReachableLineColor = InReachableLineColor;
	ClearedLineColor = InClearedLineColor;
	InvalidateLayoutAndVolatility();
}

void UMA_RunMapLineLayerWidget::SetSelectionFocus(int32 InSelectedNodeID)
{
	SelectedNodeID = InSelectedNodeID;
	InvalidateLayoutAndVolatility();
}

void UMA_RunMapLineLayerWidget::ClearSelectionFocus()
{
	SelectedNodeID = INDEX_NONE;
	ExitAnimationProgress = 0.f;
	InvalidateLayoutAndVolatility();
}

void UMA_RunMapLineLayerWidget::SetExitAnimationProgress(float InProgress)
{
	ExitAnimationProgress = FMath::Clamp(InProgress, 0.f, 1.f);
	InvalidateLayoutAndVolatility();
}

int32 UMA_RunMapLineLayerWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	const int32 ResultLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const float ParentOpacity = InWidgetStyle.GetColorAndOpacityTint().A;
	const float ExitAlphaMultiplier = 1.f - FMath::InterpEaseIn(0.f, 1.f, ExitAnimationProgress, 2.f);
	const float ExitThicknessMultiplier = FMath::Lerp(1.f, MinExitThicknessMultiplier, FMath::InterpEaseIn(0.f, 1.f, ExitAnimationProgress, 2.f));

	for (const FMA_RunMapNode& FromNode : CachedMapData.Nodes)
	{
		const FVector2D* FromCenter = CachedNodeCenters.Find(FromNode.NodeID);
		if (!FromCenter)
		{
			continue;
		}

		for (int32 ToNodeID : FromNode.ConnectedNodeIDs)
		{
			const FMA_RunMapNode* ToNode = FindNode(ToNodeID);
			const FVector2D* ToCenter = CachedNodeCenters.Find(ToNodeID);
			if (!ToNode || !ToCenter)
			{
				continue;
			}

			FLinearColor LineColor = LockedLineColor;
			if (FromNode.bCleared && ToNode->bVisited)
			{
				LineColor = ClearedLineColor;
			}
			else if (FromNode.NodeID == CachedMapData.CurrentNodeID && ToNode->bReachable)
			{
				LineColor = ReachableLineColor;
			}
			else if (CachedMapData.CurrentNodeID == INDEX_NONE && ToNode->FloorIndex == 0 && ToNode->bReachable)
			{
				LineColor = ReachableLineColor;
			}

			const bool bHasSelectionFocus = SelectedNodeID != INDEX_NONE;
			const bool bFocusedLine = IsFocusedLine(FromNode, ToNodeID);
			const float FocusOpacityMultiplier = !bHasSelectionFocus
				? 1.f
				: (bFocusedLine ? FocusedLineOpacityMultiplier : UnfocusedLineOpacityMultiplier);
			const float FocusThicknessMultiplier = bFocusedLine ? FocusedLineThicknessMultiplier : 1.f;
			LineColor.A *= ParentOpacity * FocusOpacityMultiplier * ExitAlphaMultiplier;

			const float EffectiveLineThickness = FMath::Max(LineThickness * FocusThicknessMultiplier * ExitThicknessMultiplier, 0.1f);

			TArray<FVector2D> Points;
			Points.Add(*FromCenter);
			Points.Add(*ToCenter);
			FSlateDrawElement::MakeLines(
				OutDrawElements,
				ResultLayer,
				AllottedGeometry.ToPaintGeometry(),
				Points,
				ESlateDrawEffect::None,
				LineColor,
				true,
				EffectiveLineThickness);
		}
	}

	return ResultLayer + 1;
}

const FMA_RunMapNode* UMA_RunMapLineLayerWidget::FindNode(int32 NodeID) const
{
	return CachedMapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}

bool UMA_RunMapLineLayerWidget::IsFocusedLine(const FMA_RunMapNode& FromNode, int32 ToNodeID) const
{
	if (SelectedNodeID == INDEX_NONE)
	{
		return false;
	}

	if (ToNodeID != SelectedNodeID)
	{
		return false;
	}

	if (CachedMapData.CurrentNodeID == INDEX_NONE)
	{
		if (const FMA_RunMapNode* ToNode = FindNode(ToNodeID))
		{
			return ToNode->FloorIndex == 0 && ToNode->bReachable;
		}
		return false;
	}

	return FromNode.NodeID == CachedMapData.CurrentNodeID;
}
