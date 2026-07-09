#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MA_PlayerProgressSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGemCountChanged, int32, NewGemCount);

UCLASS()
class MOCHIADVANTURE_API UMA_PlayerProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Progress|Gem")
	void AddGems(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Progress|Gem")
	bool SpendGems(int32 Amount);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Progress|Gem")
	int32 GetTotalGems() const { return TotalGems; }

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void LoadProgress();

	UFUNCTION(BlueprintCallable, Category = "Progress")
	void SaveProgress() const;

	UPROPERTY(BlueprintAssignable, Category = "Progress|Gem", meta = (ToolTip = "Gem 수량이 변경될 때 브로드캐스트됩니다. HUD나 메타 성장 UI 갱신에 사용합니다."))
	FOnGemCountChanged OnGemCountChanged;

private:
	UPROPERTY(VisibleAnywhere, Category = "Progress|Gem", meta = (ToolTip = "현재 메모리에 로드된 누적 Gem 수입니다. SaveGame과 동기화됩니다."))
	int32 TotalGems = 0;
};
