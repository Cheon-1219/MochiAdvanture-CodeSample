#pragma once

#include "CoreMinimal.h"
#include "MA_DodgeTypes.generated.h"

UENUM(BlueprintType)
enum class EDodgeDirection : uint8
{
	Forward,
	ForwardRight,
	Right,
	BackwardRight,
	Backward,
	BackwardLeft,
	Left,
	ForwardLeft,
};

USTRUCT(BlueprintType)
struct FMADodgeInputContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dodge")
	FVector MoveWorldDir = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Dodge")
	FVector AimWorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Dodge")
	bool bHasMoveWorldDir = false;

	UPROPERTY(BlueprintReadOnly, Category = "Dodge")
	bool bHasAimWorldLocation = false;
};
