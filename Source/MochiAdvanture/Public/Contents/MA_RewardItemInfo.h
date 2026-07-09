#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "MA_RewardItemInfo.generated.h"

// ──────────────────────────────────────────────────────────────────
//  EMA_RewardRarity
// ──────────────────────────────────────────────────────────────────

UENUM(BlueprintType)
enum class EMA_RewardRarity : uint8
{
	Common    UMETA(DisplayName = "Common"),
	Rare      UMETA(DisplayName = "Rare"),
	Epic      UMETA(DisplayName = "Epic"),
	Legendary UMETA(DisplayName = "Legendary"),
	Bind      UMETA(DisplayName = "Bind"),
	Heal      UMETA(DisplayName = "Heal"),
	Curse     UMETA(DisplayName = "Curse"),
	Origin    UMETA(DisplayName = "Origin"),
	Shop      UMETA(DisplayName = "Shop"),
	None      UMETA(DisplayName = " "),
};

UENUM(BlueprintType)
enum class EMA_RewardItemType : uint8
{
	Passive UMETA(DisplayName = "Passive"),
	Active  UMETA(DisplayName = "Active"),
};

// ──────────────────────────────────────────────────────────────────
//  EMA_OriginType
// ──────────────────────────────────────────────────────────────────

UENUM(BlueprintType)
enum class EMA_OriginType : uint8
{
	None   UMETA(DisplayName = "None"),
	Tagged UMETA(DisplayName = "Tagged"),
};

// ──────────────────────────────────────────────────────────────────
//  FMA_RewardItemInfo
//
//  보상 아이템의 UI 표시용 메타데이터.
//  AMA_RoomRewardActor 에디터 디테일 패널에서 직접 편집 가능.
// ──────────────────────────────────────────────────────────────────

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RewardItemInfo
{
	GENERATED_BODY()

	// 아이템 이름 (UI 상단에 표시)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText ItemName;

	// 아이템 설명 (여러 줄 작성 가능)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = "true"))
	FText Description;

	// Run Overview 등 확장 상세 UI에서 표시할 설명
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = "true"))
	FText DetailedDescription;

	// 아이템 자체에 대한 짧은 대사 (플레이버 텍스트)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText FlavorText;

	// 아이콘 텍스처 (없으면 기본 이미지 유지)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	TSoftObjectPtr<UTexture2D> Icon;

	// 희귀도 (드롭다운으로 선택)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	EMA_RewardRarity Rarity = EMA_RewardRarity::Common;

	// 보상 타입. 일반 보상은 Passive, ActiveSkill 보상은 Active.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	EMA_RewardItemType RewardType = EMA_RewardItemType::Passive;

	// true이면 이미 획득해도 Available Reward 후보에 다시 등장할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	bool bCanDuplicate = true;

	// 수령 방법 힌트 (기본: "E 키로 수령")
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText InteractHint = FText::FromString(TEXT("E 키로 수령"));
};
