#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Contents/MA_RewardItemInfo.h"
#include "Contents/MA_ResolvedReward.h"
#include "Interface/MA_RoomTransitionCleanupInterface.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "MA_RunShopNPC.generated.h"

class AMA_CharacterBase;
class AMA_RoomRewardActor;
class UMA_RewardInfoWidget;
class UMA_RunShopWidget;
class USphereComponent;
class UWidgetComponent;

UENUM(BlueprintType)
enum class EMA_RunShopOfferType : uint8
{
	Reward UMETA(DisplayName = "Reward"),
	Stat   UMETA(DisplayName = "Stat"),
	None   UMETA(DisplayName = "None"),
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RunShopStatCandidate
{
	GENERATED_BODY()

	FMA_RunShopStatCandidate() = default;

	FMA_RunShopStatCandidate(EMA_PlayerStatType InStatType, float InAmount)
		: StatType(InStatType)
		, Amount(InAmount)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Stat", meta = (ToolTip = "상점 스탯 상품이 증가시킬 스탯 종류입니다."))
	EMA_PlayerStatType StatType = EMA_PlayerStatType::Damage;

	/** 0이면 후보에서 제외된다. ProjectileCount/Pierce는 반올림한 정수값을 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Stat", meta = (ToolTip = "증가시킬 수치입니다. 0이면 후보에서 제외됩니다. ProjectileCount와 Pierce는 반올림한 정수값을 사용합니다."))
	float Amount = 0.f;
};

USTRUCT(BlueprintType)
struct MOCHIADVANTURE_API FMA_RunShopOffer
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "상품 종류입니다. Reward는 보상 지급, Stat은 고정 스탯 증가입니다."))
	EMA_RunShopOfferType OfferType = EMA_RunShopOfferType::None;

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "Reward 상품일 때 표시/지급에 사용할 확정 보상입니다."))
	FMA_ResolvedReward Reward;

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "상점 UI에 표시할 상품 이름, 설명, 아이콘, 희귀도 정보입니다."))
	FMA_RewardItemInfo RewardInfo;

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "Stat 상품일 때 플레이어에게 적용할 고정 스탯 증가값입니다."))
	FMAStatModifier StatModifier;

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "상품 구매에 필요한 Soul 비용입니다."))
	int32 Cost = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "구매 완료 여부입니다. true면 Sold Out으로 표시되고 다시 구매할 수 없습니다."))
	bool bSoldOut = false;
};

UCLASS()
class MOCHIADVANTURE_API AMA_RunShopNPC : public AActor, public IMA_RoomTransitionCleanupInterface
{
	GENERATED_BODY()

public:
	AMA_RunShopNPC();

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void CloseShop(bool bShowInteractWidget = true);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Shop")
	int32 GetOfferCount() const { return Offers.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Shop")
	bool GetOffer(int32 OfferIndex, FMA_RunShopOffer& OutOffer) const;

	UFUNCTION(BlueprintCallable, Category = "Shop")
	bool CanPurchaseOffer(int32 OfferIndex, AMA_CharacterBase* Player) const;

	UFUNCTION(BlueprintCallable, Category = "Shop")
	bool PurchaseOffer(int32 OfferIndex, AMA_CharacterBase* Player);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Shop|UI")
	FText GetShopDisplayName() const { return ShopDisplayName; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Shop|UI")
	FText GetShopDescription() const { return ShopDescription; }

	virtual void HandleRoomTransitionCleanup_Implementation() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "플레이어가 상점 NPC와 상호작용할 수 있는 감지 구체입니다."))
	TObjectPtr<USphereComponent> InteractSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ToolTip = "상호작용 가능 안내 위젯을 표시하는 위젯 컴포넌트입니다."))
	TObjectPtr<UWidgetComponent> InfoWidgetComp;

	UPROPERTY(EditDefaultsOnly, Category = "Shop|UI", meta = (ToolTip = "상점 인터랙션 시 화면에 띄울 상점 UI 위젯 클래스입니다. MA_RunShopWidget 기반 WBP를 지정하세요."))
	TSubclassOf<UMA_RunShopWidget> ShopWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Shop|UI", meta = (ToolTip = "NPC 근처에서 상호작용 안내를 표시할 정보 위젯 클래스입니다. 기존 RewardInfoWidget 계열을 지정할 수 있습니다."))
	TSubclassOf<UMA_RewardInfoWidget> InfoWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|UI", meta = (ToolTip = "NPC 근처에 표시되는 상호작용 안내 정보입니다. 이름, 설명, 아이콘, 힌트를 설정합니다."))
	FMA_RewardItemInfo InteractInfo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|UI", meta = (ToolTip = "상점 UI 상단에 표시할 상점 이름입니다."))
	FText ShopDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|UI", meta = (MultiLine = "true", ToolTip = "상점 UI에 표시할 설명 문구입니다."))
	FText ShopDescription;

	UPROPERTY(EditDefaultsOnly, Category = "Shop|UI", meta = (ToolTip = "플레이어가 상점 NPC와 상호작용할 수 있는 거리입니다. 단위는 cm입니다."))
	float InteractSphereRadius = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Offers", meta = (ClampMin = "0", ToolTip = "Available 보상 상품 개수입니다. 기본값은 3개입니다."))
	int32 AvailableRewardOfferCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Offers", meta = (ClampMin = "0", ToolTip = "Shop 전용 보상 상품 개수입니다. RewardItemPoolData에서 Rarity가 Shop인 보상만 뽑습니다. 기본값은 2개입니다."))
	int32 ShopRewardOfferCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Offers", meta = (ClampMin = "1", ToolTip = "상품 한 칸을 채우기 위해 보상 후보를 다시 뽑는 최대 시도 횟수입니다. 후보가 부족할 때 빈 슬롯이 생기는 것을 줄입니다."))
	int32 OfferGenerationAttemptsPerSlot = 16;

	/** Available 보상 슬롯이 사용할 희귀도 가중치. NPC마다 조절한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Reward", meta = (ToolTip = "Available 보상 3개를 생성할 때 사용할 희귀도별 등장 가중치입니다. 값이 0 이하인 희귀도는 뽑히지 않습니다."))
	TMap<EMA_RewardRarity, float> AvailableRewardRarityWeights;

	/** RewardInfo.Rarity별 구매 비용. Shop 전용 보상은 Shop 키를 사용한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Cost", meta = (ToolTip = "보상 상품의 희귀도별 Soul 가격입니다. Shop 전용 보상은 Shop 키의 가격을 사용합니다."))
	TMap<EMA_RewardRarity, int32> RewardRarityCosts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Cost", meta = (ClampMin = "0", ToolTip = "작은 스탯 증가 상품의 Soul 가격입니다."))
	int32 SmallStatCost = 15;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Cost", meta = (ClampMin = "0", ToolTip = "큰 스탯 증가 상품의 Soul 가격입니다."))
	int32 LargeStatCost = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (ToolTip = "작은 스탯 증가 상품이 UI에서 표시할 희귀도입니다. 색상/라벨 표시용입니다."))
	EMA_RewardRarity SmallStatDisplayRarity = EMA_RewardRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (ToolTip = "큰 스탯 증가 상품이 UI에서 표시할 희귀도입니다. 색상/라벨 표시용입니다."))
	EMA_RewardRarity LargeStatDisplayRarity = EMA_RewardRarity::Rare;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (TitleProperty = "StatType", ToolTip = "작은 스탯 증가 상품 후보 목록입니다. Amount가 0인 항목은 후보에서 제외됩니다."))
	TArray<FMA_RunShopStatCandidate> SmallStatCandidates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (TitleProperty = "StatType", ToolTip = "큰 스탯 증가 상품 후보 목록입니다. Amount가 0인 항목은 후보에서 제외됩니다."))
	TArray<FMA_RunShopStatCandidate> LargeStatCandidates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (ToolTip = "작은 스탯 증가 상품 이름 포맷입니다. {0} 위치에 스탯 이름이 들어갑니다. 예: Small {0} Boost"))
	FText SmallStatOfferNameFormat;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Stat", meta = (ToolTip = "큰 스탯 증가 상품 이름 포맷입니다. {0} 위치에 스탯 이름이 들어갑니다. 예: Large {0} Boost"))
	FText LargeStatOfferNameFormat;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Shop|Offers", meta = (ToolTip = "런타임에 생성된 현재 상점 상품 목록입니다. 최초 오픈 후 유지되며 구매한 항목은 Sold Out 처리됩니다."))
	TArray<FMA_RunShopOffer> Offers;

private:
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void RegisterInitialOverlappingPlayer();
	bool RegisterOverlappingPlayer(AMA_CharacterBase* Player);
	void UnregisterOverlappingPlayer(AMA_CharacterBase* Player);
	void OnPlayerInteract();
	void OpenShop(AMA_CharacterBase* Player);
	void ShowInfoWidget();
	void HideInfoWidget();
	void RefreshInfoWidget();
	void EnsureOffersGenerated(AMA_CharacterBase* Player);
	bool GenerateRewardOffer(AMA_CharacterBase* Player, const TMap<EMA_RewardRarity, float>& RarityWeights,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>& InOutPickedRewardClasses);
	bool GenerateFixedRarityRewardOffer(AMA_CharacterBase* Player, EMA_RewardRarity Rarity,
		TSet<TSoftClassPtr<AMA_RoomRewardActor>>& InOutPickedRewardClasses);
	bool GenerateStatOffer(const TArray<FMA_RunShopStatCandidate>& Candidates, int32 Cost,
		EMA_RewardRarity DisplayRarity, const FText& NameFormat);
	EMA_RewardRarity PickRarityFromWeights(const TMap<EMA_RewardRarity, float>& RarityWeights) const;
	int32 GetCostForRarity(EMA_RewardRarity Rarity) const;
	bool CanAddOffer() const;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> OverlappingPlayer;

	UPROPERTY()
	TObjectPtr<AMA_CharacterBase> InteractingPlayer;

	UPROPERTY()
	TObjectPtr<UMA_RunShopWidget> ShopWidget;

	FGameplayTag InteractCCTag;
	FDelegateHandle InteractHandle;
	bool bOffersGenerated = false;
};
