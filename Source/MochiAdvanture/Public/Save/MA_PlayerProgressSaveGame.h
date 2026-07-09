#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MA_PlayerProgressSaveGame.generated.h"

UCLASS()
class MOCHIADVANTURE_API UMA_PlayerProgressSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Progress|Gem", meta = (ToolTip = "저장된 누적 Gem 수입니다. 런이 끝나도 유지되는 메타 성장 재화입니다."))
	int32 TotalGems = 0;
};
