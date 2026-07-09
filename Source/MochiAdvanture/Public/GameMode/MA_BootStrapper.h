#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_BootStrapper.generated.h"

// ──────────────────────────────────────────────────────────────────
//  AMA_BootStrapper
//
//  퍼시스턴트 레벨에 배치. 게임 시작 시 런을 자동으로 시작한다.
//  GameMode와 RunSubsystem이 준비된 후 StreamingSubsystem을 통해
//  첫 번째 룸을 로드한다.
// ──────────────────────────────────────────────────────────────────

UCLASS()
class MOCHIADVANTURE_API AMA_BootStrapper : public AActor
{
	GENERATED_BODY()

public:
	AMA_BootStrapper();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	bool bAutoStartRun = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run")
	bool bRandomSeed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Run", meta = (EditCondition = "!bRandomSeed"))
	int32 Seed = 0;

	UFUNCTION(BlueprintCallable, Category = "Run")
	void StartRun();
};