#pragma once

#include "CoreMinimal.h"
#include "MA_ActiveSkillTypes.generated.h"

/** ActiveSkill 실행 시 입력 계층에서 전달하는 공통 컨텍스트. */
USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMAActiveSkillInputContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ActiveSkill")
	FVector MoveWorldDir = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "ActiveSkill")
	FVector AimWorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "ActiveSkill")
	bool bHasMoveWorldDir = false;

	UPROPERTY(BlueprintReadOnly, Category = "ActiveSkill")
	bool bHasAimWorldLocation = false;
};
