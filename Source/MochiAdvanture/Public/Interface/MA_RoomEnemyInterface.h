#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_RoomEnemyInterface.generated.h"

// ──────────────────────────────────────────────────────────────────
//  UMA_RoomEnemyInterface
//
//  적 클래스가 구현해야 하는 인터페이스.
//  BeginPlay에서 GameMode에 자신을 등록하고,
//  사망 시 NotifyEnemyDied를 호출한다.
//
//  사용 예 (C++):
//    void AMyEnemy::BeginPlay()
//    {
//        Super::BeginPlay();
//        if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
//            GM->RegisterEnemy(this);
//    }
//
//    void AMyEnemy::Die()
//    {
//        if (AMA_RunGameMode* GM = Cast<AMA_RunGameMode>(GetWorld()->GetAuthGameMode()))
//            GM->NotifyEnemyDied(this);
//        Destroy();
//    }
//
//  사용 예 (Blueprint):
//    BeginPlay → GetGameMode → Cast → RegisterEnemy(Self)
//    OnDeath   → GetGameMode → Cast → NotifyEnemyDied(Self)
// ──────────────────────────────────────────────────────────────────

UINTERFACE(MinimalAPI, Blueprintable)
class UMA_RoomEnemyInterface : public UInterface
{
	GENERATED_BODY()
};

class MOCHIADVANTURE_API IMA_RoomEnemyInterface
{
	GENERATED_BODY()

public:
	// 적의 현재 생존 여부
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Enemy")
	bool IsAlive() const;

	// 외부에서 강제로 즉사시킬 때 (옵션)
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Enemy")
	void ForceKill();
};