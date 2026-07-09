#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MA_DamagableInterface.generated.h"

UINTERFACE()
class UMA_DamagableInterface : public UInterface
{
	GENERATED_BODY()
};

/** 데미지를 받을 수 있는 액터에 구현하는 인터페이스. OrbitSphere 등 충돌 기반 공격의 타겟 필터로 사용. */
class MOCHIADVANTURE_API IMA_DamagableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damagable")
	bool IsAlive() const;
};
