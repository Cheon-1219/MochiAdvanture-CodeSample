#include "UI/MA_RunMapNodeWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/SlateTypes.h"

void UMA_RunMapNodeWidget::NativeConstruct()
{
	Super::NativeConstruct();

	CacheBaseRenderScaleIfNeeded();
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	if (NodeButton)
	{
		if (bUseTransparentButtonStyle)
		{
			ApplyTransparentButtonStyle();
		}

		NodeButton->OnClicked.RemoveDynamic(this, &UMA_RunMapNodeWidget::HandleButtonClicked);
		NodeButton->OnClicked.AddDynamic(this, &UMA_RunMapNodeWidget::HandleButtonClicked);
		NodeButton->OnHovered.RemoveDynamic(this, &UMA_RunMapNodeWidget::HandleButtonHovered);
		NodeButton->OnHovered.AddDynamic(this, &UMA_RunMapNodeWidget::HandleButtonHovered);
		NodeButton->OnUnhovered.RemoveDynamic(this, &UMA_RunMapNodeWidget::HandleButtonUnhovered);
		NodeButton->OnUnhovered.AddDynamic(this, &UMA_RunMapNodeWidget::HandleButtonUnhovered);
		NodeButton->OnPressed.RemoveDynamic(this, &UMA_RunMapNodeWidget::HandleButtonPressed);
		NodeButton->OnPressed.AddDynamic(this, &UMA_RunMapNodeWidget::HandleButtonPressed);
		NodeButton->OnReleased.RemoveDynamic(this, &UMA_RunMapNodeWidget::HandleButtonReleased);
		NodeButton->OnReleased.AddDynamic(this, &UMA_RunMapNodeWidget::HandleButtonReleased);

		// Keep the button enabled so it only acts as an input layer; node state visuals are handled here.
		NodeButton->SetIsEnabled(true);
	}

	ApplyInteractionVisualsImmediate();
}

void UMA_RunMapNodeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ApplyInteractionVisuals(InDeltaTime);
}

void UMA_RunMapNodeWidget::InitializeMapNode(const FMA_RunMapNode& InNode, EMA_RunMapNodeState InState)
{
	Node = InNode;
	NodeState = InState;
	bIsHovered = false;
	bIsPressed = false;
	bDimmedForSelection = false;

	if (RoomTypeText)
	{
		RoomTypeText->SetText(UEnum::GetDisplayValueAsText(Node.RoomType));
	}

	if (RoomTypeImage)
	{
		if (const FSlateBrush* IconBrush = RoomTypeIconBrushes.Find(Node.RoomType))
		{
			RoomTypeImage->SetBrush(*IconBrush);
			RoomTypeImage->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			RoomTypeImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (NodeBorder)
	{
		NodeBorder->SetBrushColor(ResolveStateColor(NodeState));
	}

	if (NodeButton)
	{
		NodeButton->SetIsEnabled(true);
	}

	ApplyInteractionVisualsImmediate();
	OnNodeStateUpdated(Node, NodeState);
}

void UMA_RunMapNodeWidget::SetReadOnly(bool bInReadOnly)
{
	bReadOnly = bInReadOnly;
	bIsHovered = false;
	bIsPressed = false;
	ApplyInteractionVisualsImmediate();
}

void UMA_RunMapNodeWidget::PlayIntroAnimation(float StartDelay)
{
	CacheBaseRenderScaleIfNeeded();

	IntroElapsedTime = -FMath::Max(StartDelay, 0.f);
	bIntroAnimationPlaying = true;
	ApplyInteractionVisualsImmediate();
}

void UMA_RunMapNodeWidget::PlaySelectionPulse()
{
	SelectionPulseElapsedTime = 0.f;
	bSelectionPulsePlaying = true;
}

void UMA_RunMapNodeWidget::SetDimmedForSelection(bool bInDimmed)
{
	bDimmedForSelection = bInDimmed;
}

void UMA_RunMapNodeWidget::HandleButtonClicked()
{
	if (!IsNodeInteractable())
	{
		return;
	}

	PlayButtonSound(ClickSound);
	OnRunMapNodeClicked.Broadcast(Node.NodeID);
}

void UMA_RunMapNodeWidget::HandleButtonHovered()
{
	if (IsNodeInteractable())
	{
		bIsHovered = true;
		PlayButtonSound(HoverSound);
	}
}

void UMA_RunMapNodeWidget::HandleButtonUnhovered()
{
	bIsHovered = false;
	bIsPressed = false;
}

void UMA_RunMapNodeWidget::HandleButtonPressed()
{
	if (IsNodeInteractable())
	{
		bIsPressed = true;
		PlayButtonSound(PressedSound);
	}
}

void UMA_RunMapNodeWidget::HandleButtonReleased()
{
	bIsPressed = false;
}

void UMA_RunMapNodeWidget::ApplyTransparentButtonStyle() const
{
	if (!NodeButton)
	{
		return;
	}

	FSlateBrush EmptyBrush;
	EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;

	FButtonStyle TransparentStyle;
	TransparentStyle.SetNormal(EmptyBrush);
	TransparentStyle.SetHovered(EmptyBrush);
	TransparentStyle.SetPressed(EmptyBrush);
	TransparentStyle.SetDisabled(EmptyBrush);
	NodeButton->SetStyle(TransparentStyle);
}

void UMA_RunMapNodeWidget::PlayButtonSound(USoundBase* Sound) const
{
	if (!Sound)
	{
		return;
	}

	UGameplayStatics::PlaySound2D(this, Sound, SFXVolumeMultiplier, SFXPitchMultiplier);
}

void UMA_RunMapNodeWidget::CacheBaseRenderScaleIfNeeded()
{
	if (bHasCachedBaseRenderScale)
	{
		return;
	}

	BaseRenderScale = GetRenderTransform().Scale;
	BaseRenderTranslation = GetRenderTransform().Translation;
	bHasCachedBaseRenderScale = true;
}

void UMA_RunMapNodeWidget::ApplyInteractionVisuals(float InDeltaTime)
{
	CacheBaseRenderScaleIfNeeded();
	UpdateAnimationState(InDeltaTime);

	const bool bInteractable = IsNodeInteractable();
	const float TargetScaleMultiplier = bInteractable && bIsPressed ? PressedScale : (bInteractable && bIsHovered ? HoverScale : 1.f);
	const float TargetRenderOpacity = bDimmedForSelection ? SelectionDimOpacity : 1.f;
	const FLinearColor TargetBorderColor = ResolveTargetColor();
	const FLinearColor TargetContentColor = ResolveTargetContentColor();

	CurrentScaleMultiplier = FMath::FInterpTo(CurrentScaleMultiplier, TargetScaleMultiplier, InDeltaTime, VisualInterpSpeed);
	CurrentRenderOpacity = FMath::FInterpTo(CurrentRenderOpacity, TargetRenderOpacity, InDeltaTime, VisualInterpSpeed);
	CurrentBorderColor.R = FMath::FInterpTo(CurrentBorderColor.R, TargetBorderColor.R, InDeltaTime, VisualInterpSpeed);
	CurrentBorderColor.G = FMath::FInterpTo(CurrentBorderColor.G, TargetBorderColor.G, InDeltaTime, VisualInterpSpeed);
	CurrentBorderColor.B = FMath::FInterpTo(CurrentBorderColor.B, TargetBorderColor.B, InDeltaTime, VisualInterpSpeed);
	CurrentBorderColor.A = FMath::FInterpTo(CurrentBorderColor.A, TargetBorderColor.A, InDeltaTime, VisualInterpSpeed);
	CurrentContentColor.R = FMath::FInterpTo(CurrentContentColor.R, TargetContentColor.R, InDeltaTime, VisualInterpSpeed);
	CurrentContentColor.G = FMath::FInterpTo(CurrentContentColor.G, TargetContentColor.G, InDeltaTime, VisualInterpSpeed);
	CurrentContentColor.B = FMath::FInterpTo(CurrentContentColor.B, TargetContentColor.B, InDeltaTime, VisualInterpSpeed);
	CurrentContentColor.A = FMath::FInterpTo(CurrentContentColor.A, TargetContentColor.A, InDeltaTime, VisualInterpSpeed);

	const float AnimationScaleMultiplier = ResolveIntroScaleMultiplier() * ResolvePulseScaleMultiplier();
	SetRenderScale(BaseRenderScale * CurrentScaleMultiplier * AnimationScaleMultiplier);
	SetRenderOpacity(CurrentRenderOpacity * ResolveIntroAlpha());
	SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, ResolveIntroOffsetY()));

	if (NodeBorder)
	{
		NodeBorder->SetBrushColor(CurrentBorderColor);
	}

	if (RoomTypeImage)
	{
		RoomTypeImage->SetColorAndOpacity(CurrentContentColor);
	}

	if (RoomTypeText)
	{
		RoomTypeText->SetColorAndOpacity(FSlateColor(CurrentContentColor));
	}
}

void UMA_RunMapNodeWidget::ApplyInteractionVisualsImmediate()
{
	CacheBaseRenderScaleIfNeeded();

	CurrentScaleMultiplier = 1.f;
	CurrentRenderOpacity = bDimmedForSelection ? SelectionDimOpacity : 1.f;
	CurrentBorderColor = ResolveTargetColor();
	CurrentContentColor = ResolveTargetContentColor();

	const float AnimationScaleMultiplier = ResolveIntroScaleMultiplier() * ResolvePulseScaleMultiplier();
	SetRenderScale(BaseRenderScale * CurrentScaleMultiplier * AnimationScaleMultiplier);
	SetRenderOpacity(CurrentRenderOpacity * ResolveIntroAlpha());
	SetRenderTranslation(BaseRenderTranslation + FVector2D(0.f, ResolveIntroOffsetY()));

	if (NodeBorder)
	{
		NodeBorder->SetBrushColor(CurrentBorderColor);
	}

	if (RoomTypeImage)
	{
		RoomTypeImage->SetColorAndOpacity(CurrentContentColor);
	}

	if (RoomTypeText)
	{
		RoomTypeText->SetColorAndOpacity(FSlateColor(CurrentContentColor));
	}
}

void UMA_RunMapNodeWidget::UpdateAnimationState(float InDeltaTime)
{
	if (bIntroAnimationPlaying)
	{
		IntroElapsedTime += InDeltaTime;
		if (IntroElapsedTime >= IntroDuration)
		{
			IntroElapsedTime = IntroDuration;
			bIntroAnimationPlaying = false;
		}
	}

	if (bSelectionPulsePlaying)
	{
		SelectionPulseElapsedTime += InDeltaTime;
		if (SelectionPulseElapsedTime >= SelectionPulseDuration)
		{
			SelectionPulseElapsedTime = SelectionPulseDuration;
			bSelectionPulsePlaying = false;
		}
	}
}

float UMA_RunMapNodeWidget::ResolveIntroAlpha() const
{
	if (!bIntroAnimationPlaying && IntroElapsedTime >= IntroDuration)
	{
		return 1.f;
	}

	const float Progress = IntroDuration > 0.f ? FMath::Clamp(IntroElapsedTime / IntroDuration, 0.f, 1.f) : 1.f;
	return FMath::InterpEaseOut(0.f, 1.f, Progress, 2.f);
}

float UMA_RunMapNodeWidget::ResolveIntroScaleMultiplier() const
{
	if (!bIntroAnimationPlaying && IntroElapsedTime >= IntroDuration)
	{
		return 1.f;
	}

	const float Progress = IntroDuration > 0.f ? FMath::Clamp(IntroElapsedTime / IntroDuration, 0.f, 1.f) : 1.f;
	if (Progress < 0.68f)
	{
		const float RiseProgress = FMath::Clamp(Progress / 0.68f, 0.f, 1.f);
		return FMath::InterpEaseOut(IntroStartScale, IntroOvershootScale, RiseProgress, 2.f);
	}

	const float SettleProgress = FMath::Clamp((Progress - 0.68f) / 0.32f, 0.f, 1.f);
	return FMath::InterpEaseInOut(IntroOvershootScale, 1.f, SettleProgress, 2.f);
}

float UMA_RunMapNodeWidget::ResolveIntroOffsetY() const
{
	if (!bIntroAnimationPlaying && IntroElapsedTime >= IntroDuration)
	{
		return 0.f;
	}

	const float Progress = IntroDuration > 0.f ? FMath::Clamp(IntroElapsedTime / IntroDuration, 0.f, 1.f) : 1.f;
	return FMath::InterpEaseOut(IntroOffsetY, 0.f, Progress, 2.f);
}

float UMA_RunMapNodeWidget::ResolvePulseScaleMultiplier() const
{
	if (!bSelectionPulsePlaying && SelectionPulseElapsedTime >= SelectionPulseDuration)
	{
		return 1.f;
	}

	const float Progress = SelectionPulseDuration > 0.f ? FMath::Clamp(SelectionPulseElapsedTime / SelectionPulseDuration, 0.f, 1.f) : 1.f;
	if (Progress < 0.45f)
	{
		const float RiseProgress = FMath::Clamp(Progress / 0.45f, 0.f, 1.f);
		return FMath::InterpEaseOut(1.f, SelectionPulseScale, RiseProgress, 2.f);
	}

	const float SettleProgress = FMath::Clamp((Progress - 0.45f) / 0.55f, 0.f, 1.f);
	return FMath::InterpEaseInOut(SelectionPulseScale, 1.f, SettleProgress, 2.f);
}

FLinearColor UMA_RunMapNodeWidget::ResolveTargetColor() const
{
	const bool bInteractable = IsNodeInteractable();
	const float ColorMultiplier = bInteractable
		? (bIsPressed ? PressedColorMultiplier : (bIsHovered ? HoverColorMultiplier : 1.f))
		: InactiveColorMultiplier;
	const FLinearColor StateColor = ResolveStateColor(NodeState);

	return FLinearColor(
		FMath::Clamp(StateColor.R * ColorMultiplier, 0.f, 1.f),
		FMath::Clamp(StateColor.G * ColorMultiplier, 0.f, 1.f),
		FMath::Clamp(StateColor.B * ColorMultiplier, 0.f, 1.f),
		StateColor.A);
}

FLinearColor UMA_RunMapNodeWidget::ResolveTargetContentColor() const
{
	const bool bInteractable = IsNodeInteractable();
	const float ContentMultiplier = bInteractable && bIsPressed ? PressedColorMultiplier : (bInteractable ? 1.f : InactiveColorMultiplier);

	return FLinearColor(ContentMultiplier, ContentMultiplier, ContentMultiplier, 1.f);
}

FLinearColor UMA_RunMapNodeWidget::ResolveStateColor(EMA_RunMapNodeState State) const
{
	switch (State)
	{
	case EMA_RunMapNodeState::Reachable:
		return ReachableColor;
	case EMA_RunMapNodeState::Visited:
		return VisitedColor;
	case EMA_RunMapNodeState::Current:
		return CurrentColor;
	case EMA_RunMapNodeState::Cleared:
		return ClearedColor;
	case EMA_RunMapNodeState::Boss:
		return BossColor;
	case EMA_RunMapNodeState::Locked:
	default:
		return LockedColor;
	}
}

bool UMA_RunMapNodeWidget::IsNodeInteractable() const
{
	return !bReadOnly && NodeState == EMA_RunMapNodeState::Reachable;
}
