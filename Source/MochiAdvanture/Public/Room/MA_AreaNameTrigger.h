#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MA_AreaNameTrigger.generated.h"

class UBoxComponent;
class USceneComponent;
class UMA_AreaNameWidget;

UCLASS()
class MOCHIADVANTURE_API AMA_AreaNameTrigger : public AActor
{
	GENERATED_BODY()

public:
	AMA_AreaNameTrigger();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Area Name")
	TSubclassOf<UMA_AreaNameWidget> GetAreaNameWidgetClass() const { return AreaNameWidgetClass; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Area Name")
	FText GetAreaNameText() const { return AreaNameText; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Area Name")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Area Name")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Area Name")
	TSubclassOf<UMA_AreaNameWidget> AreaNameWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Area Name")
	FText AreaNameText;
};
