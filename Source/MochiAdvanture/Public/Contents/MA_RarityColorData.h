#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Materials/MaterialInterface.h"
#include "Contents/MA_RewardItemInfo.h"
#include "MA_RarityColorData.generated.h"

// ──────────────────────────────────────────────────────────────────
//  UMA_RarityColorData
//
//  희귀도(EMA_RewardRarity)별 Border/텍스트 색상 + 머터리얼 테이블.
//  프로젝트 세팅(MA_RunSystemSettings)에서 에셋을 지정하면
//  위젯과 RoomRewardActor가 런타임에 꺼내서 사용한다.
// ──────────────────────────────────────────────────────────────────

UCLASS(BlueprintType)
class MOCHIADVANTURE_API UMA_RarityColorData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** 희귀도 → Border/텍스트 색상 매핑 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	TMap<EMA_RewardRarity, FLinearColor> RarityColors;

	/** 희귀도 → BaseMesh 머터리얼 매핑 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	TMap<EMA_RewardRarity, TSoftObjectPtr<UMaterialInterface>> RarityMaterials;

	/** 지정된 희귀도의 색을 반환. 키가 없으면 White 반환. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Rarity")
	FLinearColor GetColor(EMA_RewardRarity Rarity) const
	{
		if (const FLinearColor* Found = RarityColors.Find(Rarity))
		{
			return *Found;
		}
		return FLinearColor::White;
	}

	/** 지정된 희귀도의 머터리얼을 반환. 키가 없거나 미설정이면 nullptr 반환. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Rarity")
	UMaterialInterface* GetMaterial(EMA_RewardRarity Rarity) const
	{
		if (const TSoftObjectPtr<UMaterialInterface>* Found = RarityMaterials.Find(Rarity))
		{
			return Found->LoadSynchronous();
		}
		return nullptr;
	}
};
