#include "UI/MA_RunMapWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Player/MA_CharacterBase.h"
#include "Run/MA_RunMapGenerationData.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "UI/MA_RunMapLineLayerWidget.h"
#include "UI/MA_RunMapNodeWidget.h"

void UMA_RunMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	CacheBaseRenderTransformIfNeeded();

	if (UGameInstance* GI = GetGameInstance())
	{
		RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>();
		if (RunSubsystem)
		{
			RunSubsystem->OnSoulCountChanged.AddDynamic(this, &UMA_RunMapWidget::HandleSoulCountChanged);
			RunSubsystem->OnCurseStackChanged.AddDynamic(this, &UMA_RunMapWidget::HandleCurseStackChanged);
		}
	}

	BindOwnerCharacter();
	RefreshInfoTexts();
}

void UMA_RunMapWidget::NativeDestruct()
{
	if (OwnerCharacter)
	{
		OwnerCharacter->OnRuntimeStatChanged.RemoveDynamic(this, &UMA_RunMapWidget::HandleRuntimeStatChanged);
	}

	if (RunSubsystem)
	{
		RunSubsystem->OnSoulCountChanged.RemoveDynamic(this, &UMA_RunMapWidget::HandleSoulCountChanged);
		RunSubsystem->OnCurseStackChanged.RemoveDynamic(this, &UMA_RunMapWidget::HandleCurseStackChanged);
	}

	Super::NativeDestruct();
}

void UMA_RunMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	ApplyPendingScrollToNode();
	ApplyRunMapAnimation(InDeltaTime);
}

void UMA_RunMapWidget::InitializeRunMap()
{
	RunSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	BindOwnerCharacter();
	RefreshInfoTexts();
	RefreshRunMap();
	PlayIntroAnimation();
}

void UMA_RunMapWidget::RefreshRunMap()
{
	if (!RunSubsystem)
	{
		RunSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMA_RunSubsystem>() : nullptr;
	}

	if (!RunSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[RunMapWidget] RefreshRunMap: RunSubsystem을 찾을 수 없습니다."));
		return;
	}

	CachedMapData = RunSubsystem->GetRunMapData();
	RefreshInfoTexts();
	UE_LOG(LogTemp, Verbose, TEXT("[RunMapWidget] RefreshRunMap | Nodes=%d | CurrentNodeID=%d | BossNodeID=%d | Region=%d | Seed=%d"),
		CachedMapData.Nodes.Num(),
		CachedMapData.CurrentNodeID,
		CachedMapData.BossNodeID,
		CachedMapData.RegionIndex,
		CachedMapData.Seed);

	if (const UMA_RunMapGenerationData* Config = RunSubsystem->GetRunMapGenerationData())
	{
		NodeWidgetSize = Config->NodeWidgetSize;
		CanvasPadding = Config->CanvasPadding;
		LineThickness = Config->LineThickness;
		MapCanvasDesiredSize = FVector2D(
			Config->MapWidth + CanvasPadding * 2.f + NodeWidgetSize.X,
			FMath::Max(1, Config->TotalFloors - 1) * Config->FloorYSpacing + CanvasPadding * 2.f + NodeWidgetSize.Y);
	}

	RebuildNodes();
}

void UMA_RunMapWidget::SetReadOnly(bool bInReadOnly)
{
	bReadOnly = bInReadOnly;

	for (UMA_RunMapNodeWidget* NodeWidget : NodeWidgets)
	{
		if (NodeWidget)
		{
			NodeWidget->SetReadOnly(bReadOnly);
		}
	}
}

void UMA_RunMapWidget::PlayIntroAnimation()
{
	CacheBaseRenderTransformIfNeeded();
	bExitAnimationPlaying = false;
	if (LineLayerWidget)
	{
		LineLayerWidget->ClearSelectionFocus();
	}

	if (!bEnableIntroAnimation)
	{
		bIntroAnimationPlaying = false;
		SetRenderOpacity(1.f);
		SetRenderTranslation(BaseRenderTranslation);
		return;
	}

	IntroElapsedTime = 0.f;
	bIntroAnimationPlaying = true;
	SetRenderOpacity(0.f);
	SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, IntroOffsetY));
}

void UMA_RunMapWidget::PlayExitAnimation()
{
	CacheBaseRenderTransformIfNeeded();
	bIntroAnimationPlaying = false;
	bExitAnimationPlaying = true;
	ExitElapsedTime = 0.f;
	if (LineLayerWidget)
	{
		LineLayerWidget->SetExitAnimationProgress(0.f);
	}
}

void UMA_RunMapWidget::PlaySelectionExitAnimation(int32 SelectedNodeID)
{
	if (bExitAnimationPlaying)
	{
		return;
	}

	for (UMA_RunMapNodeWidget* NodeWidget : NodeWidgets)
	{
		if (!NodeWidget)
		{
			continue;
		}

		const bool bSelectedNode = NodeWidget->GetNodeID() == SelectedNodeID;
		NodeWidget->SetDimmedForSelection(!bSelectedNode);
		if (bSelectedNode)
		{
			NodeWidget->PlaySelectionPulse();
		}
	}

	if (LineLayerWidget)
	{
		LineLayerWidget->SetSelectionFocus(SelectedNodeID);
		LineLayerWidget->SetExitAnimationProgress(0.f);
	}

	CacheBaseRenderTransformIfNeeded();
	bIntroAnimationPlaying = false;
	bExitAnimationPlaying = true;
	ExitElapsedTime = -FMath::Max(SelectionExitDelay, 0.f);
}

void UMA_RunMapWidget::HandleRuntimeStatChanged(const FMAPlayerRuntimeStatSet& Stats)
{
	UpdateHealthTexts(Stats);
}

void UMA_RunMapWidget::HandleSoulCountChanged(int32 NewSoulCount)
{
	UpdateSoulText(NewSoulCount);
}

void UMA_RunMapWidget::HandleCurseStackChanged(int32 NewCurseStack)
{
	UpdateCurseStackText(NewCurseStack);
}

void UMA_RunMapWidget::HandleNodeClicked(int32 NodeID)
{
	if (bReadOnly || bExitAnimationPlaying)
	{
		return;
	}

	OnRunMapNodeSelected.Broadcast(NodeID);
}

void UMA_RunMapWidget::BindOwnerCharacter()
{
	AMA_CharacterBase* CurrentOwnerCharacter = Cast<AMA_CharacterBase>(GetOwningPlayerPawn());
	if (OwnerCharacter == CurrentOwnerCharacter)
	{
		return;
	}

	if (OwnerCharacter)
	{
		OwnerCharacter->OnRuntimeStatChanged.RemoveDynamic(this, &UMA_RunMapWidget::HandleRuntimeStatChanged);
	}

	OwnerCharacter = CurrentOwnerCharacter;
	if (OwnerCharacter)
	{
		OwnerCharacter->OnRuntimeStatChanged.AddDynamic(this, &UMA_RunMapWidget::HandleRuntimeStatChanged);
	}
}

void UMA_RunMapWidget::RefreshInfoTexts()
{
	BindOwnerCharacter();

	if (OwnerCharacter)
	{
		UpdateHealthTexts(OwnerCharacter->GetRuntimeStats());
	}

	if (RunSubsystem)
	{
		UpdateSoulText(RunSubsystem->GetTotalSouls());
		UpdateDepthText();
		UpdateCurseStackText(RunSubsystem->GetCurseStack());
	}
}

void UMA_RunMapWidget::UpdateHealthTexts(const FMAPlayerRuntimeStatSet& Stats)
{
	if (CurrentHealthText)
	{
		CurrentHealthText->SetText(FText::AsNumber(FMath::CeilToInt(Stats.CurrentHealth)));
	}

	if (MaxHealthText)
	{
		MaxHealthText->SetText(FText::AsNumber(FMath::CeilToInt(Stats.MaxHealth)));
	}
}

void UMA_RunMapWidget::UpdateSoulText(int32 SoulCount)
{
	if (SoulCountText)
	{
		SoulCountText->SetText(FText::AsNumber(SoulCount));
	}
}

void UMA_RunMapWidget::UpdateDepthText()
{
	if (!DepthText || !RunSubsystem)
	{
		return;
	}

	const int32 DisplayDepth = RunSubsystem->GetRunState().CurrentDepth + 1;
	DepthText->SetText(FText::AsNumber(DisplayDepth));
}

void UMA_RunMapWidget::UpdateCurseStackText(int32 CurseStack)
{
	if (CurseStackText)
	{
		CurseStackText->SetText(FText::AsNumber(CurseStack));
	}
}

void UMA_RunMapWidget::RebuildNodes()
{
	NodeCenters.Reset();
	NodeWidgetsByID.Reset();
	PendingScrollTargetNodeID = INDEX_NONE;
	bPendingScrollToTarget = false;

	if (!MapCanvas || !NodeWidgetClass)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[RunMapWidget] RebuildNodes 실패 | MapCanvas=%s | NodeWidgetClass=%s | Nodes=%d"),
			MapCanvas ? TEXT("Valid") : TEXT("NULL"),
			NodeWidgetClass ? *GetNameSafe(NodeWidgetClass) : TEXT("NULL"),
			CachedMapData.Nodes.Num());
		return;
	}

	if (MapCanvasSizeBox)
	{
		MapCanvasSizeBox->SetWidthOverride(MapCanvasDesiredSize.X);
		MapCanvasSizeBox->SetHeightOverride(MapCanvasDesiredSize.Y);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[RunMapWidget] MapCanvasSizeBox가 바인딩되지 않았습니다. ScrollBox가 CanvasPanel 크기를 작게 판단하면 스크롤이 안 될 수 있습니다."));
	}

	MapCanvas->ClearChildren();
	NodeWidgets.Reset();
	LineLayerWidget = nullptr;

	LineLayerWidget = CreateWidget<UMA_RunMapLineLayerWidget>(GetOwningPlayer(), UMA_RunMapLineLayerWidget::StaticClass());
	if (LineLayerWidget)
	{
		MapCanvas->AddChild(LineLayerWidget);
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(LineLayerWidget->Slot))
		{
			CanvasSlot->SetAutoSize(false);
			CanvasSlot->SetPosition(FVector2D::ZeroVector);
			CanvasSlot->SetSize(MapCanvasDesiredSize);
			CanvasSlot->SetZOrder(0);
		}
	}

	for (const FMA_RunMapNode& Node : CachedMapData.Nodes)
	{
		UMA_RunMapNodeWidget* NodeWidget = CreateWidget<UMA_RunMapNodeWidget>(GetOwningPlayer(), NodeWidgetClass);
		if (!NodeWidget)
		{
			continue;
		}

		NodeWidget->InitializeMapNode(Node, ResolveNodeState(Node));
		NodeWidget->SetReadOnly(bReadOnly);
		NodeWidget->OnRunMapNodeClicked.AddDynamic(this, &UMA_RunMapWidget::HandleNodeClicked);

		MapCanvas->AddChild(NodeWidget);
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(NodeWidget->Slot))
		{
			const FVector2D Center = ToWidgetPosition(Node);
			CanvasSlot->SetAutoSize(false);
			CanvasSlot->SetSize(NodeWidgetSize);
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetPosition(Center);
			CanvasSlot->SetZOrder(1);
			NodeCenters.Add(Node.NodeID, Center);
		}

		NodeWidgets.Add(NodeWidget);
		NodeWidgetsByID.Add(Node.NodeID, NodeWidget);
		NodeWidget->PlayIntroAnimation(ResolveNodeIntroDelay(Node));
	}

	if (LineLayerWidget)
	{
		LineLayerWidget->SetLineData(CachedMapData, NodeCenters, LineThickness, LockedLineColor, ReachableLineColor, ClearedLineColor);
	}

	RequestScrollToNode(ResolveInitialScrollTargetNodeID());
}

EMA_RunMapNodeState UMA_RunMapWidget::ResolveNodeState(const FMA_RunMapNode& Node) const
{
	if (Node.NodeID == CachedMapData.CurrentNodeID)
	{
		return Node.bCleared ? EMA_RunMapNodeState::Cleared : EMA_RunMapNodeState::Current;
	}
	if (Node.RoomType == ERoomType::Boss)
	{
		return Node.bReachable ? EMA_RunMapNodeState::Reachable : EMA_RunMapNodeState::Boss;
	}
	if (Node.bCleared)
	{
		return EMA_RunMapNodeState::Cleared;
	}
	if (Node.bVisited)
	{
		return EMA_RunMapNodeState::Visited;
	}
	if (Node.bReachable)
	{
		return EMA_RunMapNodeState::Reachable;
	}
	return EMA_RunMapNodeState::Locked;
}

FVector2D UMA_RunMapWidget::ToWidgetPosition(const FMA_RunMapNode& Node) const
{
	const float LogicalMapHeight = FMath::Max(0.f, MapCanvasDesiredSize.Y - CanvasPadding * 2.f - NodeWidgetSize.Y);
	return FVector2D(Node.Position2D.X + CanvasPadding, LogicalMapHeight - Node.Position2D.Y + CanvasPadding);
}

float UMA_RunMapWidget::ResolveNodeIntroDelay(const FMA_RunMapNode& Node) const
{
	const int32 CurrentFloorIndex = [&]()
	{
		if (const FMA_RunMapNode* CurrentNode = FindNode(CachedMapData.CurrentNodeID))
		{
			return CurrentNode->FloorIndex;
		}
		return 0;
	}();

	const int32 FloorDistance = FMath::Abs(Node.FloorIndex - CurrentFloorIndex);
	const float Delay = static_cast<float>(FloorDistance) * NodeIntroStagger
		+ static_cast<float>(FMath::Max(Node.ColumnIndex, 0)) * NodeIntroStagger * 0.35f;
	return FMath::Clamp(Delay, 0.f, NodeIntroMaxDelay);
}

int32 UMA_RunMapWidget::ResolveInitialScrollTargetNodeID() const
{
	for (const FMA_RunMapNode& Node : CachedMapData.Nodes)
	{
		if (Node.bReachable)
		{
			return Node.NodeID;
		}
	}

	return CachedMapData.CurrentNodeID;
}

void UMA_RunMapWidget::RequestScrollToNode(int32 NodeID)
{
	if (NodeID == INDEX_NONE)
	{
		return;
	}

	PendingScrollTargetNodeID = NodeID;
	bPendingScrollToTarget = true;
}

void UMA_RunMapWidget::ApplyPendingScrollToNode()
{
	if (!bPendingScrollToTarget || !MapScrollBox)
	{
		return;
	}

	TWeakObjectPtr<UMA_RunMapNodeWidget>* TargetWidgetPtr = NodeWidgetsByID.Find(PendingScrollTargetNodeID);
	UMA_RunMapNodeWidget* TargetWidget = TargetWidgetPtr ? TargetWidgetPtr->Get() : nullptr;
	if (!TargetWidget)
	{
		bPendingScrollToTarget = false;
		PendingScrollTargetNodeID = INDEX_NONE;
		return;
	}

	MapScrollBox->ScrollWidgetIntoView(TargetWidget, false, EDescendantScrollDestination::Center);

	bPendingScrollToTarget = false;
	PendingScrollTargetNodeID = INDEX_NONE;
}

void UMA_RunMapWidget::CacheBaseRenderTransformIfNeeded()
{
	if (bHasCachedBaseRenderTransform)
	{
		return;
	}

	BaseRenderTranslation = GetRenderTransform().Translation;
	bHasCachedBaseRenderTransform = true;
}

void UMA_RunMapWidget::ApplyRunMapAnimation(float InDeltaTime)
{
	CacheBaseRenderTransformIfNeeded();

	if (bExitAnimationPlaying)
	{
		ExitElapsedTime += InDeltaTime;
		if (ExitElapsedTime < 0.f)
		{
			SetRenderOpacity(1.f);
			SetRenderTranslation(BaseRenderTranslation);
			if (LineLayerWidget)
			{
				LineLayerWidget->SetExitAnimationProgress(0.f);
			}
			return;
		}

		const float Progress = ExitFadeDuration > 0.f ? FMath::Clamp(ExitElapsedTime / ExitFadeDuration, 0.f, 1.f) : 1.f;
		const float EasedProgress = FMath::InterpEaseIn(0.f, 1.f, Progress, 2.f);
		if (LineLayerWidget)
		{
			LineLayerWidget->SetExitAnimationProgress(Progress);
		}
		SetRenderOpacity(1.f - EasedProgress);
		SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, ExitOffsetY * EasedProgress));

		if (Progress >= 1.f)
		{
			FinishExitAnimation();
		}
		return;
	}

	if (bIntroAnimationPlaying)
	{
		IntroElapsedTime += InDeltaTime;

		const float Progress = IntroFadeDuration > 0.f ? FMath::Clamp(IntroElapsedTime / IntroFadeDuration, 0.f, 1.f) : 1.f;
		const float EasedProgress = FMath::InterpEaseOut(0.f, 1.f, Progress, 2.f);
		SetRenderOpacity(EasedProgress);
		SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, FMath::Lerp(IntroOffsetY, 0.f, EasedProgress)));

		if (Progress >= 1.f)
		{
			bIntroAnimationPlaying = false;
			SetRenderOpacity(1.f);
			SetRenderTranslation(BaseRenderTranslation);
		}
	}
}

void UMA_RunMapWidget::FinishExitAnimation()
{
	bExitAnimationPlaying = false;
	SetRenderOpacity(0.f);
	SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, ExitOffsetY));
	OnRunMapExitAnimationFinished.Broadcast();
}

const FMA_RunMapNode* UMA_RunMapWidget::FindNode(int32 NodeID) const
{
	return CachedMapData.Nodes.FindByPredicate([NodeID](const FMA_RunMapNode& Node)
	{
		return Node.NodeID == NodeID;
	});
}
