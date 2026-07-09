#include "Room/MA_RoomChoicePortal.h"

#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Subsystem/MA_RoomStreamingSubsystem.h"

AMA_RoomChoicePortal::AMA_RoomChoicePortal()
{
	DebugRoomTypeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DebugRoomTypeText"));
	DebugRoomTypeText->SetupAttachment(GetRootComponent());
	DebugRoomTypeText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	DebugRoomTypeText->SetHorizontalAlignment(EHTA_Center);
	DebugRoomTypeText->SetVerticalAlignment(EVRTA_TextCenter);
	DebugRoomTypeText->SetWorldSize(28.0f);
	DebugRoomTypeText->SetTextRenderColor(FColor::White);
	DebugRoomTypeText->SetHiddenInGame(true);
	DebugRoomTypeText->SetVisibility(false);

	DebugRewardThemeTokenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DebugRewardThemeTokenText"));
	DebugRewardThemeTokenText->SetupAttachment(GetRootComponent());
	DebugRewardThemeTokenText->SetRelativeLocation(FVector(0.0f, 0.0f, 155.0f));
	DebugRewardThemeTokenText->SetHorizontalAlignment(EHTA_Center);
	DebugRewardThemeTokenText->SetVerticalAlignment(EVRTA_TextCenter);
	DebugRewardThemeTokenText->SetWorldSize(18.0f);
	DebugRewardThemeTokenText->SetTextRenderColor(FColor::Cyan);
	DebugRewardThemeTokenText->SetHiddenInGame(true);
	DebugRewardThemeTokenText->SetVisibility(false);
}

void AMA_RoomChoicePortal::AssignExitOffer(const FMA_RoomExitOffer& Offer)
{
	AssignedExitOffer = Offer;
	bHasAssignedExitOffer = Offer.RoomType != ERoomType::Error
		&& !Offer.GeneratedRoom.Room.GetLevelName().IsNone();
	UpdateDebugOfferText();

	if (bHasAssignedExitOffer)
	{
		OnExitOfferAssigned(AssignedExitOffer);
	}
	else
	{
		OnExitOfferCleared();
	}
}

void AMA_RoomChoicePortal::ClearExitOffer()
{
	AssignedExitOffer = FMA_RoomExitOffer();
	bHasAssignedExitOffer = false;
	LockPortal();
	UpdateDebugOfferText();
	OnExitOfferCleared();
}

bool AMA_RoomChoicePortal::StartPortalTransition()
{
	if (!bHasAssignedExitOffer)
	{
		return Super::StartPortalTransition();
	}

	UMA_RoomStreamingSubsystem* StreamingSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UMA_RoomStreamingSubsystem>() : nullptr;
	return IsValid(StreamingSubsystem)
		&& StreamingSubsystem->MoveToNextGeneratedRoom(AssignedExitOffer.GeneratedRoom);
}

void AMA_RoomChoicePortal::UpdateDebugOfferText()
{
	if (DebugRoomTypeText)
	{
		FString RoomTypeName = TEXT("None");
		if (bHasAssignedExitOffer)
		{
			if (const UEnum* RoomTypeEnum = StaticEnum<ERoomType>())
			{
				RoomTypeName = RoomTypeEnum->GetNameStringByValue(static_cast<int64>(AssignedExitOffer.RoomType));
			}
		}

		DebugRoomTypeText->SetText(FText::FromString(FString::Printf(TEXT("Room: %s"), *RoomTypeName)));
		DebugRoomTypeText->SetHiddenInGame(!bHasAssignedExitOffer);
		DebugRoomTypeText->SetVisibility(bHasAssignedExitOffer);
	}

	if (DebugRewardThemeTokenText)
	{
		FString TokenName = TEXT("None");
		if (bHasAssignedExitOffer && AssignedExitOffer.RewardThemeToken.IsValid())
		{
			TokenName = AssignedExitOffer.RewardThemeToken.ToString();
		}

		DebugRewardThemeTokenText->SetText(FText::FromString(FString::Printf(TEXT("Token: %s"), *TokenName)));
		DebugRewardThemeTokenText->SetHiddenInGame(!bHasAssignedExitOffer);
		DebugRewardThemeTokenText->SetVisibility(bHasAssignedExitOffer);
	}
}
