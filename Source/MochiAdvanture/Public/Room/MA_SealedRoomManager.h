#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_SealedRoomManager.generated.h"

class AMA_SealedRoomActor;
class UMA_RunSubsystem;

/**
 * 봉인된 방 선택 아이템들을 조율하는 레벨 배치용 매니저.
 *
 * 하나가 선택되면 나머지 아이템에는 만료 이벤트만 전달한다.
 * 실제 숨김/충돌 비활성화/Destroy/디졸브 연출은 각 아이템 BP가 처리한다.
 */
UCLASS()
class MOCHIADVANTURE_API AMA_SealedRoomManager : public AActor
{
	GENERATED_BODY()

public:
	AMA_SealedRoomManager();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleSealedRoomItemSelected(AMA_SealedRoomActor* SelectedItem);

	void GenerateItemsForChoices();

	/** 선택 처리와 Gate Open 호출이 끝난 뒤 BP에서 후속 연출을 이어간다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sealed Room")
	void OnSealedRoomOpened(AMA_SealedRoomActor* SelectedItem);

	/** 레벨에 배치된 선택 후보 아이템들. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sealed Room", meta = (TitleProperty = "SealedRoomInteractInfo.ItemName"))
	TArray<TObjectPtr<AMA_SealedRoomActor>> SealedRoomItems;

	/** MA_SealedRoomGateInterface를 구현한 문/장벽 액터. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sealed Room", meta = (ToolTip = "MA_SealedRoomGateInterface를 구현해야 OpenSealedRoomGate가 호출됩니다."))
	TObjectPtr<AActor> SealedRoomGateActor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sealed Room")
	bool bItemSelected = false;

	UPROPERTY()
	TObjectPtr<UMA_RunSubsystem> RunSubsystem;
};
