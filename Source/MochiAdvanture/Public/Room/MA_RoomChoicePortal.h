#pragma once

#include "CoreMinimal.h"
#include "Room/MA_RoomExitPortal.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "MA_RoomChoicePortal.generated.h"

class UTextRenderComponent;

/**
 * Hades식 다음 방 후보를 표시하고 직접 이동하는 출구 포탈.
 * 후보가 없으면 베이스 RoomExitPortal의 RunMap fallback 흐름을 사용한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_RoomChoicePortal : public AMA_RoomExitPortal
{
	GENERATED_BODY()

public:
	AMA_RoomChoicePortal();

	UFUNCTION(BlueprintCallable, Category = "Portal|Offer")
	void AssignExitOffer(const FMA_RoomExitOffer& Offer);

	UFUNCTION(BlueprintCallable, Category = "Portal|Offer")
	void ClearExitOffer();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Portal|Offer")
	bool HasAssignedExitOffer() const { return bHasAssignedExitOffer; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Portal|Offer")
	FMA_RoomExitOffer GetAssignedExitOffer() const { return AssignedExitOffer; }

	/** 후보가 할당될 때 Blueprint에서 아이콘/텍스트/Elite 강조 표시를 갱신한다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Offer")
	void OnExitOfferAssigned(const FMA_RoomExitOffer& Offer);

	UFUNCTION(BlueprintImplementableEvent, Category = "Portal|Offer")
	void OnExitOfferCleared();

protected:
	virtual bool StartPortalTransition() override;

	void UpdateDebugOfferText();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Offer", meta = (ToolTip = "현재 이 포탈에 다음 방 후보가 할당되어 있는지 여부입니다."))
	bool bHasAssignedExitOffer = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Offer", meta = (ToolTip = "이 포탈을 통해 이동할 다음 방 후보 정보입니다. 방 타입과 보상 테마 토큰을 포함합니다."))
	FMA_RoomExitOffer AssignedExitOffer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Debug", meta = (ToolTip = "임시 디버그 표시용 RoomType 텍스트입니다."))
	TObjectPtr<UTextRenderComponent> DebugRoomTypeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal|Debug", meta = (ToolTip = "임시 디버그 표시용 RewardThemeToken 텍스트입니다."))
	TObjectPtr<UTextRenderComponent> DebugRewardThemeTokenText;
};
