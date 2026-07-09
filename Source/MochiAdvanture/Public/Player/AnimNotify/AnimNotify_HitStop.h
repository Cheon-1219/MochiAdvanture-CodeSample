// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_HitStop.generated.h"

UCLASS()
class MOCHIADVANTURE_API UAnimNotify_HitStop : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop")
	float TimeDilation = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitStop")
	float Duration = 0.06f;
};
