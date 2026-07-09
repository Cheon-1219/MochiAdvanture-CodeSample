#include "Room/MA_RoomRewardActor.h"

#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/PlayerController.h"
#include "Player/Controller/MA_PlayerControllerBase.h"
#include "Room/MA_ActiveSkillRoomRewardActor.h"
#include "Subsystem/MA_RunSubsystem.h"
#include "Player/MA_CharacterBase.h"
#include "Player/ActiveSkill/MA_ActiveSkill.h"
#include "Player/Components/MA_ActiveSkillComponent.h"
#include "Player/Components/MA_CombatComponent.h"
#include "Player/PlayerState/MA_PlayerStateBase.h"
#include "UI/MA_RewardInfoWidget.h"
#include "Blueprint/UserWidget.h"
#include "GameMode/MA_RunSystemSettings.h"
#include "Contents/MA_RarityColorData.h"
#include "Contents/MA_RewardGrantUtils.h"
#include "Contents/MA_RewardTokenPayloadDataAsset.h"

namespace
{
struct FMARewardTokenDescriptionLine
{
	int32 Priority = 0;
	FString SortKey;
	FText Text;
};

FString GetRewardTokenFallbackDisplayName(const FGameplayTag& TokenTag)
{
	const FString TagString = TokenTag.ToString();
	FString Left;
	FString Right;
	if (TagString.Split(TEXT("."), &Left, &Right, ESearchCase::CaseSensitive, ESearchDir::FromEnd))
	{
		return Right;
	}

	return TagString;
}
}

AMA_RoomRewardActor::AMA_RoomRewardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	// ── 수령 판정 구체 (루트) ────────────────────────────────────
	CollectSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollectSphere"));
	CollectSphere->SetSphereRadius(80.f);
	CollectSphere->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(CollectSphere);

	// ── 받침 메시 ────────────────────────────────────────────────
	BaseMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMeshComp->SetupAttachment(CollectSphere);
	BaseMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// ── 아이템 메시 (받침의 자식) ─────────────────────────────────
	ItemMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RewardMesh"));
	ItemMeshComp->SetupAttachment(BaseMeshComp);
	ItemMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// ── UI 감지 구체 (CollectSphere 보다 큰 반경) ─────────────────
	InfoSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InfoSphere"));
	InfoSphere->SetupAttachment(CollectSphere);
	InfoSphere->SetSphereRadius(InfoSphereRadius);
	InfoSphere->SetCollisionProfileName(TEXT("Trigger"));

	// ── 월드 스페이스 위젯 컴포넌트 ──────────────────────────────
	InfoWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InfoWidgetComp"));
	InfoWidgetComp->SetupAttachment(CollectSphere);
	InfoWidgetComp->SetWidgetSpace(EWidgetSpace::Screen);
	InfoWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoWidgetComp->SetVisibility(false);
}

void AMA_RoomRewardActor::HandleRoomTransitionCleanup_Implementation()
{
	HideInfoWidget();
	Destroy();
}

void AMA_RoomRewardActor::ExpireReward()
{
	OnRewardExpired();
	// HideInfoWidget();
	// Destroy();
}

void AMA_RoomRewardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	bResolvedRewardInfoDirty = true;
	InfoSphere->SetSphereRadius(InfoSphereRadius);

	// Rarity에 따라 BaseMesh 머터리얼 적용
	if (const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>())
	{
		if (UMA_RarityColorData* ColorData = Settings->RarityColorData.LoadSynchronous())
		{
			if (UMaterialInterface* Mat = ColorData->GetMaterial(RewardInfo.Rarity))
			{
				BaseMeshComp->SetMaterial(0, Mat);
			}
		}
	}
}

void AMA_RoomRewardActor::BeginPlay()
{
	Super::BeginPlay();

	ResolveRandomSetTokens();

	// 위젯 클래스 지정 및 초기 데이터 설정
	if (RewardInfoWidgetClass)
	{
		InfoWidgetComp->SetWidgetClass(RewardInfoWidgetClass);
		InfoWidgetComp->InitWidget();

		if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
		{
			Widget->SetRewardInfo(GetRewardInfo());
			Widget->SetReadyToCollect(false);
		}
	}

	// InfoSphere 오버랩 이벤트 바인딩
	InfoSphere->OnComponentBeginOverlap.AddDynamic(this, &AMA_RoomRewardActor::OnInfoSphereBeginOverlap);
	InfoSphere->OnComponentEndOverlap.AddDynamic(this, &AMA_RoomRewardActor::OnInfoSphereEndOverlap);
	RegisterInitialOverlappingPlayer();

	// 연출 시간 후 수령 가능 상태로 전환
	GetWorldTimerManager().SetTimer(
		PresentationTimerHandle,
		this,
		&AMA_RoomRewardActor::OnPresentationFinished,
		FMath::Max(PresentationDuration, 0.f),
		false
	);
}

void AMA_RoomRewardActor::OnPresentationFinished()
{
	bReadyToCollect = true;
	OnRewardPresented();

	// 이미 플레이어가 범위 안에 있으면 이 시점에 UI 표시
	if (OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

// ──────────────────────────────────────────────────────────────────
//  오버랩 이벤트
// ──────────────────────────────────────────────────────────────────

void AMA_RoomRewardActor::OnInfoSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_RoomRewardActor::OnInfoSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UnregisterOverlappingPlayer(Cast<AMA_CharacterBase>(OtherActor));
}

void AMA_RoomRewardActor::RegisterInitialOverlappingPlayer()
{
	if (!InfoSphere)
	{
		return;
	}

	InfoSphere->UpdateOverlaps();

	TArray<AActor*> OverlappingActors;
	InfoSphere->GetOverlappingActors(OverlappingActors, AMA_CharacterBase::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (RegisterOverlappingPlayer(Cast<AMA_CharacterBase>(Actor)))
		{
			return;
		}
	}
}

bool AMA_RoomRewardActor::RegisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (bCollected || !Player || !Player->IsLocallyControlled())
	{
		return false;
	}

	if (Player == OverlappingPlayer)
	{
		return true;
	}

	if (OverlappingPlayer)
	{
		UnregisterOverlappingPlayer(OverlappingPlayer);
	}

	OverlappingPlayer = Player;

	if (bReadyToCollect)
	{
		ShowInfoWidget();
	}

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		InteractDelegateHandle = PC->OnInteract.AddUObject(this, &AMA_RoomRewardActor::OnPlayerInteract);
		InteractHeldDelegateHandle = PC->OnInteractHeld.AddUObject(this, &AMA_RoomRewardActor::OnPlayerInteractHeld);
	}

	return true;
}

void AMA_RoomRewardActor::UnregisterOverlappingPlayer(AMA_CharacterBase* Player)
{
	if (!Player || Player != OverlappingPlayer)
	{
		return;
	}

	if (AMA_PlayerControllerBase* PC = Cast<AMA_PlayerControllerBase>(Player->GetController()))
	{
		if (InteractDelegateHandle.IsValid())
		{
			PC->OnInteract.Remove(InteractDelegateHandle);
		}
		if (InteractHeldDelegateHandle.IsValid())
		{
			PC->OnInteractHeld.Remove(InteractHeldDelegateHandle);
		}
	}

	InteractDelegateHandle.Reset();
	InteractHeldDelegateHandle.Reset();
	OverlappingPlayer = nullptr;
	HideInfoWidget();
}

// ──────────────────────────────────────────────────────────────────
//  위젯 표시 / 숨김
// ──────────────────────────────────────────────────────────────────

void AMA_RoomRewardActor::ShowInfoWidget()
{
	if (!RewardInfoWidgetClass)
	{
		return;
	}

	if (UMA_RewardInfoWidget* Widget = Cast<UMA_RewardInfoWidget>(InfoWidgetComp->GetUserWidgetObject()))
	{
		Widget->SetReadyToCollect(bReadyToCollect);
	}

	InfoWidgetComp->SetVisibility(true);
}

void AMA_RoomRewardActor::HideInfoWidget()
{
	InfoWidgetComp->SetVisibility(false);
}

// ──────────────────────────────────────────────────────────────────
//  보상 수령
// ──────────────────────────────────────────────────────────────────

void AMA_RoomRewardActor::CollectReward(APawn* Collector)
{
	if (bCollected || !bReadyToCollect || bPendingActiveSkillReplacement)
	{
		return;
	}

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(Collector);

	if (Character && ShouldOpenActiveSkillReplacement(Character))
	{
		if (OpenActiveSkillReplacement(Character))
		{
			return;
		}

		UE_LOG(LogTemp, Warning, TEXT("[Reward] Failed to open ActiveSkill replacement UI for %s."), *GetName());
		return;
	}

	if (Character && !TryApplyRewardToCharacter(Character))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Reward] Failed to apply reward %s to %s."), *GetName(), *GetNameSafe(Character));
		return;
	}

	FinishCollectReward(Collector);
}

void AMA_RoomRewardActor::FinishCollectReward(APawn* Collector, bool bRecordRunCollection, bool bGrantRewardEvent)
{
	if (bCollected)
	{
		return;
	}

	AMA_CharacterBase* Character = Cast<AMA_CharacterBase>(Collector);
	bCollected = true;
	bPendingActiveSkillReplacement = false;
	PendingActiveSkillReplacementPlayer = nullptr;

	// UI 즉시 닫기
	if (Character)
	{
		UnregisterOverlappingPlayer(Character);
	}
	else
	{
		HideInfoWidget();
	}

	// 수령한 보상 클래스를 런 서브시스템에 기록 (다음 룸부터 재등장 방지, Heal은 제외)
	if (bRecordRunCollection)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UMA_RunSubsystem* RunSubsystem = GI->GetSubsystem<UMA_RunSubsystem>())
			{
				NotifyRunSubsystemOfCollection(RunSubsystem, GetClass(), Character);
			}
		}
	}

	// Blueprint 이벤트: 추가 연출 등
	if (bGrantRewardEvent)
	{
		OnRewardGranted(Collector);
	}
	OnRewardActorCollected.Broadcast(this);

	// SetActorHiddenInGame(true);
	// SetActorEnableCollision(false);
	// SetLifeSpan(2.f);
}

void AMA_RoomRewardActor::DisableOwnInteraction()
{
	UnregisterOverlappingPlayer(OverlappingPlayer);
	InfoSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InfoSphere->SetGenerateOverlapEvents(false);
}

void AMA_RoomRewardActor::SetReadyImmediately()
{
	GetWorldTimerManager().ClearTimer(PresentationTimerHandle);
	bReadyToCollect = true;

	if (OverlappingPlayer)
	{
		ShowInfoWidget();
	}
}

void AMA_RoomRewardActor::ApplyEffectsTo(AMA_CharacterBase* Character)
{
	GrantEffectToCharacter(Character);
}

bool AMA_RoomRewardActor::TryApplyRewardToCharacter(AMA_CharacterBase* Character)
{
	if (!Character)
	{
		return false;
	}

	if (RewardInfo.RewardType == EMA_RewardItemType::Active)
	{
		return GrantActiveSkillToCharacter(Character);
	}

	GrantEffectToCharacter(Character);
	return true;
}

bool AMA_RoomRewardActor::CanApplyRewardToCharacter(AMA_CharacterBase* Character) const
{
	if (!Character)
	{
		return false;
	}

	if (RewardInfo.RewardType != EMA_RewardItemType::Active)
	{
		return true;
	}

	if (!ActiveSkillClass)
	{
		return false;
	}

	const UMA_ActiveSkillComponent* ActiveSkillComponent = Character->GetMAActiveSkillComponent();
	if (!ActiveSkillComponent)
	{
		return false;
	}

	// 슬롯이 모두 찬 새 ActiveSkill은 교체 UI에서 처리하고, 이미 보유한 ActiveSkill은 수령 시 레벨업한다.
	return true;
}

void AMA_RoomRewardActor::NotifyRunSubsystemOfCollection(UMA_RunSubsystem* RunSubsystem, TSoftClassPtr<AMA_RoomRewardActor> RewardClass, AMA_CharacterBase* Character) const
{
	const FMA_RewardItemInfo& ResolvedInfo = GetRewardInfo();
	if (!RunSubsystem || ResolvedInfo.Rarity == EMA_RewardRarity::Heal)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[RewardToken][Collection] Reward=%s Character=%s TokenCount=%d"),
		*GetNameSafe(RewardClass.Get()),
		*GetNameSafe(Character),
		SetTokens.Num());

	RunSubsystem->NotifyRewardCollectedWithSetTokens(RewardClass, ResolvedInfo, SetTokens, Character);
}

void AMA_RoomRewardActor::OnInteractTriggered_Implementation(AMA_CharacterBase* Player)
{
	CollectReward(Player);
}

void AMA_RoomRewardActor::OnPlayerInteract()
{
	if (OverlappingPlayer)
	{
		Execute_OnInteractTriggered(this, OverlappingPlayer);
	}
}

void AMA_RoomRewardActor::OnPlayerInteractHeld(float HeldDuration)
{
	if (OverlappingPlayer)
	{
		OnInteractHeld(OverlappingPlayer, HeldDuration);
	}
}

void AMA_RoomRewardActor::GrantEffectToCharacter(AMA_CharacterBase* Character)
{
	if (!Character)
	{
		return;
	}

	ApplyEffectTokensToCharacter(Character);
	// Legacy reward fields are kept for migration/reference, but token rewards are the active grant path.
	// ApplyRewardPayloadToCharacter(Character, BuildLegacyRewardPayload(), 1);
}

bool AMA_RoomRewardActor::GrantActiveSkillToCharacter(AMA_CharacterBase* Character)
{
	if (!Character || !ActiveSkillClass)
	{
		return false;
	}

	UMA_ActiveSkillComponent* ActiveSkillComponent = Character->GetMAActiveSkillComponent();
	if (!ActiveSkillComponent)
	{
		return false;
	}

	if (ActiveSkillComponent->HasSkill(ActiveSkillClass))
	{
		return ActiveSkillComponent->AddSkillLevelsByClass(ActiveSkillClass, FMath::Max(1, ActiveSkillLevel));
	}

	if (ActiveSkillComponent->FindFirstEmptySlot() != INDEX_NONE)
	{
		return ActiveSkillComponent->EquipSkillToFirstEmptySlotWithLevel(ActiveSkillClass, ActiveSkillLevel);
	}

	// 7번에서 여기서 교체 UI를 열어 선택/거절/드롭 흐름으로 이어간다.
	return false;
}

bool AMA_RoomRewardActor::ShouldOpenActiveSkillReplacement(AMA_CharacterBase* Character) const
{
	if (!Character || RewardInfo.RewardType != EMA_RewardItemType::Active || !ActiveSkillClass)
	{
		return false;
	}

	const UMA_ActiveSkillComponent* ActiveSkillComponent = Character->GetMAActiveSkillComponent();
	if (!ActiveSkillComponent || ActiveSkillComponent->HasSkill(ActiveSkillClass))
	{
		return false;
	}

	return ActiveSkillComponent->FindFirstEmptySlot() == INDEX_NONE;
}

bool AMA_RoomRewardActor::OpenActiveSkillReplacement(AMA_CharacterBase* Character)
{
	AMA_PlayerControllerBase* PlayerController = Character ? Cast<AMA_PlayerControllerBase>(Character->GetController()) : nullptr;
	if (!PlayerController)
	{
		return false;
	}

	FMAActiveSkillReplacementFinished CompletionDelegate;
	CompletionDelegate.BindUObject(this, &AMA_RoomRewardActor::HandleActiveSkillReplacementFinished);

	bPendingActiveSkillReplacement = true;
	PendingActiveSkillReplacementPlayer = Character;
	HideInfoWidget();

	if (!PlayerController->OpenActiveSkillReplacementWidget(Character, ActiveSkillClass, GetRewardInfo(), ActiveSkillLevel, CompletionDelegate))
	{
		bPendingActiveSkillReplacement = false;
		PendingActiveSkillReplacementPlayer = nullptr;
		if (OverlappingPlayer == Character)
		{
			ShowInfoWidget();
		}
		return false;
	}

	return true;
}

void AMA_RoomRewardActor::HandleActiveSkillReplacementFinished(
	bool bAccepted,
	int32 SlotIndex,
	TSubclassOf<UMA_ActiveSkill> ReplacedSkillClass,
	int32 ReplacedSkillLevel)
{
	AMA_CharacterBase* Character = PendingActiveSkillReplacementPlayer.Get();
	bPendingActiveSkillReplacement = false;
	PendingActiveSkillReplacementPlayer = nullptr;

	if (!IsValid(Character) || bCollected)
	{
		return;
	}

	if (!bAccepted)
	{
		AMA_ActiveSkillRoomRewardActor::SpawnActiveSkillRewardNearCharacter(Character, ActiveSkillClass, GetRewardInfo(), ActiveSkillLevel);
		FinishCollectReward(Character);
		return;
	}

	if (ReplacedSkillClass)
	{
		AMA_ActiveSkillRoomRewardActor::SpawnActiveSkillRewardNearCharacter(Character, ReplacedSkillClass, FMA_RewardItemInfo(), ReplacedSkillLevel);
	}

	FinishCollectReward(Character);
}

void AMA_RoomRewardActor::ResolveRandomSetTokens()
{
	const int32 PickedIndex = PickRandomSetTokenGroupIndex();
	if (PickedIndex == INDEX_NONE)
	{
		SelectedRandomSetTokenGroupIndex = INDEX_NONE;
		return;
	}

	SetResolvedRewardData(EffectTokens, BuildSetTokensWithRandomGroup(PickedIndex), PickedIndex);
}

int32 AMA_RoomRewardActor::PickRandomSetTokenGroupIndex() const
{
	TArray<int32> ValidSetIndices;
	for (int32 Index = 0; Index < RandomSetTokenGroups.Num(); ++Index)
	{
		if (!RandomSetTokenGroups[Index].SetTokens.IsEmpty())
		{
			ValidSetIndices.Add(Index);
		}
	}

	if (ValidSetIndices.IsEmpty())
	{
		return INDEX_NONE;
	}

	return ValidSetIndices[FMath::RandRange(0, ValidSetIndices.Num() - 1)];
}

TMap<FGameplayTag, int32> AMA_RoomRewardActor::BuildSetTokensWithRandomGroup(int32 RandomSetTokenGroupIndex) const
{
	TMap<FGameplayTag, int32> ResolvedSetTokens = SetTokens;
	if (!RandomSetTokenGroups.IsValidIndex(RandomSetTokenGroupIndex))
	{
		return ResolvedSetTokens;
	}

	for (const TPair<FGameplayTag, int32>& TokenEntry : RandomSetTokenGroups[RandomSetTokenGroupIndex].SetTokens)
	{
		ResolvedSetTokens.FindOrAdd(TokenEntry.Key) += TokenEntry.Value;
	}

	return ResolvedSetTokens;
}

FMA_RewardItemInfo AMA_RoomRewardActor::BuildRewardInfoForSetTokens(const TMap<FGameplayTag, int32>& InSetTokens) const
{
	return BuildRewardInfoForTokens(EffectTokens, InSetTokens);
}

FMA_RewardItemInfo AMA_RoomRewardActor::BuildRewardInfoForTokens(
	const TMap<FGameplayTag, int32>& InEffectTokens,
	const TMap<FGameplayTag, int32>& InSetTokens) const
{
	FMA_RewardItemInfo ResolvedRewardInfo = RewardInfo;
	ApplyActiveSkillDisplayFallback(ResolvedRewardInfo);

	const FText EffectTokenDescription = BuildEffectTokenDescription(InEffectTokens);
	if (!EffectTokenDescription.IsEmpty())
	{
		ResolvedRewardInfo.Description = EffectTokenDescription;
		return ResolvedRewardInfo;
	}

	const FText SetTokenDescription = BuildSetTokenDescription(InSetTokens);
	if (ResolvedRewardInfo.Description.IsEmpty() && !SetTokenDescription.IsEmpty())
	{
		ResolvedRewardInfo.Description = SetTokenDescription;
	}

	return ResolvedRewardInfo;
}

void AMA_RoomRewardActor::ApplyActiveSkillDisplayFallback(FMA_RewardItemInfo& InOutRewardInfo) const
{
	if (InOutRewardInfo.RewardType != EMA_RewardItemType::Active || !ActiveSkillClass)
	{
		return;
	}

	const UMA_ActiveSkill* SkillCDO = ActiveSkillClass->GetDefaultObject<UMA_ActiveSkill>();
	if (!SkillCDO)
	{
		return;
	}

	if (InOutRewardInfo.ItemName.IsEmpty())
	{
		InOutRewardInfo.ItemName = SkillCDO->GetDisplayName();
	}

	if (InOutRewardInfo.Description.IsEmpty())
	{
		InOutRewardInfo.Description = SkillCDO->GetDescription();
	}

	if (InOutRewardInfo.Icon.IsNull())
	{
		InOutRewardInfo.Icon = SkillCDO->GetIconImage();
	}
}

void AMA_RoomRewardActor::SetResolvedRewardData(
	const TMap<FGameplayTag, int32>& InEffectTokens,
	const TMap<FGameplayTag, int32>& InSetTokens,
	int32 InSelectedRandomSetTokenGroupIndex)
{
	EffectTokens = InEffectTokens;
	SetTokens = InSetTokens;
	SelectedRandomSetTokenGroupIndex = InSelectedRandomSetTokenGroupIndex;
	bResolvedRewardInfoDirty = true;
}

const FMA_RewardItemInfo& AMA_RoomRewardActor::GetRewardInfo() const
{
	return GetResolvedRewardInfo();
}

const UMA_RewardTokenPayloadDataAsset* AMA_RoomRewardActor::GetRewardTokenPayloadData() const
{
	if (const UMA_RewardTokenPayloadDataAsset* TokenData = RewardTokenPayloadData.LoadSynchronous())
	{
		return TokenData;
	}

	const UMA_RunSystemSettings* Settings = GetDefault<UMA_RunSystemSettings>();
	return Settings ? Settings->RewardTokenPayloadData.LoadSynchronous() : nullptr;
}

const FMA_RewardItemInfo& AMA_RoomRewardActor::GetResolvedRewardInfo() const
{
	if (!bResolvedRewardInfoDirty)
	{
		return CachedResolvedRewardInfo;
	}

	CachedResolvedRewardInfo = BuildRewardInfoForTokens(EffectTokens, SetTokens);
	bResolvedRewardInfoDirty = false;
	return CachedResolvedRewardInfo;
}

FText AMA_RoomRewardActor::BuildEffectTokenDescription() const
{
	return BuildEffectTokenDescription(EffectTokens);
}

FText AMA_RoomRewardActor::BuildEffectTokenDescription(const TMap<FGameplayTag, int32>& InEffectTokens) const
{
	if (InEffectTokens.IsEmpty())
	{
		return FText::GetEmpty();
	}

	const UMA_RewardTokenPayloadDataAsset* TokenData = GetRewardTokenPayloadData();
	TArray<FMARewardTokenDescriptionLine> Lines;
	Lines.Reserve(InEffectTokens.Num());

	for (const TPair<FGameplayTag, int32>& TokenEntry : InEffectTokens)
	{
		const FGameplayTag& TokenTag = TokenEntry.Key;
		const int32 Count = TokenEntry.Value;
		if (!TokenTag.IsValid() || Count == 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		const FText DisplayName = Payload && !Payload->DisplayName.IsEmpty()
			? Payload->DisplayName
			: FText::FromString(GetRewardTokenFallbackDisplayName(TokenTag));

		FMARewardTokenDescriptionLine Line;
		Line.Priority = Payload ? Payload->DisplayPriority : 0;
		Line.SortKey = TokenTag.ToString();
		Line.Text = FText::Format(
			FText::FromString(TEXT("{0} ({1}{2})")),
			DisplayName,
			FText::FromString(Count > 0 ? TEXT("+") : TEXT("")),
			FText::AsNumber(Count));
		Lines.Add(Line);
	}

	if (Lines.IsEmpty())
	{
		return FText::GetEmpty();
	}

	Lines.Sort([](const FMARewardTokenDescriptionLine& A, const FMARewardTokenDescriptionLine& B)
	{
		if (A.Priority != B.Priority)
		{
			return A.Priority < B.Priority;
		}

		return A.SortKey < B.SortKey;
	});

	FString DescriptionString;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		if (Index > 0)
		{
			DescriptionString += LINE_TERMINATOR;
		}

		DescriptionString += Lines[Index].Text.ToString();
	}

	return FText::FromString(DescriptionString);
}

FText AMA_RoomRewardActor::BuildSetTokenDescription() const
{
	return BuildSetTokenDescription(SetTokens);
}

FText AMA_RoomRewardActor::BuildSetTokenDescription(const TMap<FGameplayTag, int32>& InSetTokens) const
{
	if (InSetTokens.IsEmpty())
	{
		return FText::GetEmpty();
	}

	const UMA_RewardTokenPayloadDataAsset* TokenData = GetRewardTokenPayloadData();
	TArray<FMARewardTokenDescriptionLine> Lines;
	Lines.Reserve(InSetTokens.Num());

	for (const TPair<FGameplayTag, int32>& TokenEntry : InSetTokens)
	{
		const FGameplayTag& TokenTag = TokenEntry.Key;
		const int32 Count = TokenEntry.Value;
		if (!TokenTag.IsValid() || Count == 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData ? TokenData->TokenPayloads.Find(TokenTag) : nullptr;
		const FText DisplayName = Payload && !Payload->DisplayName.IsEmpty()
			? Payload->DisplayName
			: FText::FromString(GetRewardTokenFallbackDisplayName(TokenTag));

		FMARewardTokenDescriptionLine Line;
		Line.Priority = Payload ? Payload->DisplayPriority : 0;
		Line.SortKey = TokenTag.ToString();
		Line.Text = FText::Format(
			FText::FromString(TEXT("{0} ({1}{2})")),
			DisplayName,
			FText::FromString(Count > 0 ? TEXT("+") : TEXT("")),
			FText::AsNumber(Count));
		Lines.Add(Line);
	}

	if (Lines.IsEmpty())
	{
		return FText::GetEmpty();
	}

	Lines.Sort([](const FMARewardTokenDescriptionLine& A, const FMARewardTokenDescriptionLine& B)
	{
		if (A.Priority != B.Priority)
		{
			return A.Priority < B.Priority;
		}

		return A.SortKey < B.SortKey;
	});

	FString DescriptionString;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		if (Index > 0)
		{
			DescriptionString += LINE_TERMINATOR;
		}

		DescriptionString += Lines[Index].Text.ToString();
	}

	return FText::FromString(DescriptionString);
}

void AMA_RoomRewardActor::ApplyRewardPayloadToCharacter(
	AMA_CharacterBase* Character,
	const FMA_RewardTokenPayload& Payload,
	int32 Count)
{
	MARewardGrantUtils::ApplyRewardPayloadToCharacter(Character, Payload, Count);
}

void AMA_RoomRewardActor::ApplyEffectTokensToCharacter(AMA_CharacterBase* Character)
{
	if (!Character || EffectTokens.IsEmpty())
	{
		return;
	}

	const UMA_RewardTokenPayloadDataAsset* TokenData = GetRewardTokenPayloadData();
	if (!TokenData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RewardToken] %s has EffectTokens but no RewardTokenPayloadData."), *GetName());
		return;
	}

	for (const TPair<FGameplayTag, int32>& TokenEntry : EffectTokens)
	{
		const FGameplayTag& TokenTag = TokenEntry.Key;
		const int32 Count = TokenEntry.Value;

		if (!TokenTag.IsValid() || Count == 0)
		{
			continue;
		}

		const FMA_RewardTokenPayload* Payload = TokenData->TokenPayloads.Find(TokenTag);
		if (!Payload)
		{
			UE_LOG(LogTemp, Warning, TEXT("[RewardToken] %s token payload not found: %s"), *GetName(), *TokenTag.ToString());
			continue;
		}

		if (Count > 0)
		{
			ApplyRewardPayloadToCharacter(Character, *Payload, Count);
			continue;
		}

		if (!TokenTag.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("State.Stat"))))
		{
			UE_LOG(LogTemp, Warning, TEXT("[RewardToken] %s negative count ignored for non-stat token: %s"), *GetName(), *TokenTag.ToString());
			continue;
		}

		const FMA_RewardTokenPayload InversePayload = BuildInverseStatOnlyPayload(*Payload);
		ApplyRewardPayloadToCharacter(Character, InversePayload, FMath::Abs(Count));
	}
}

FMA_RewardTokenPayload AMA_RoomRewardActor::BuildInverseStatOnlyPayload(const FMA_RewardTokenPayload& Payload) const
{
	FMA_RewardTokenPayload InversePayload = Payload;

	InversePayload.StatModifier.MaxHealthAdd = -Payload.StatModifier.MaxHealthAdd;
	InversePayload.StatModifier.DamageAdd = -Payload.StatModifier.DamageAdd;
	InversePayload.StatModifier.AttackSpeedAdd = -Payload.StatModifier.AttackSpeedAdd;
	InversePayload.StatModifier.SkillCooldownAdd = -Payload.StatModifier.SkillCooldownAdd;
	InversePayload.StatModifier.ProjectileSpeedAdd = -Payload.StatModifier.ProjectileSpeedAdd;
	InversePayload.StatModifier.RangeAdd = -Payload.StatModifier.RangeAdd;
	InversePayload.StatModifier.ProjectileCountAdd = -Payload.StatModifier.ProjectileCountAdd;
	InversePayload.StatModifier.SpreadAngleAdd = -Payload.StatModifier.SpreadAngleAdd;
	InversePayload.StatModifier.MaxSpeedAdd = -Payload.StatModifier.MaxSpeedAdd;
	InversePayload.StatModifier.ProjectileScaleAdd = -Payload.StatModifier.ProjectileScaleAdd;
	InversePayload.StatModifier.PierceAdd = -Payload.StatModifier.PierceAdd;

	InversePayload.StatScaleModifier.MaxHealthScale = -Payload.StatScaleModifier.MaxHealthScale;
	InversePayload.StatScaleModifier.DamageScale = -Payload.StatScaleModifier.DamageScale;
	InversePayload.StatScaleModifier.AttackSpeedScale = -Payload.StatScaleModifier.AttackSpeedScale;
	InversePayload.StatScaleModifier.SkillCooldownScale = -Payload.StatScaleModifier.SkillCooldownScale;
	InversePayload.StatScaleModifier.ProjectileSpeedScale = -Payload.StatScaleModifier.ProjectileSpeedScale;
	InversePayload.StatScaleModifier.RangeScale = -Payload.StatScaleModifier.RangeScale;
	InversePayload.StatScaleModifier.ProjectileCountScale = -Payload.StatScaleModifier.ProjectileCountScale;
	InversePayload.StatScaleModifier.SpreadAngleScale = -Payload.StatScaleModifier.SpreadAngleScale;
	InversePayload.StatScaleModifier.MaxSpeedScale = -Payload.StatScaleModifier.MaxSpeedScale;
	InversePayload.StatScaleModifier.ProjectileScaleScale = -Payload.StatScaleModifier.ProjectileScaleScale;
	InversePayload.StatScaleModifier.PierceScale = -Payload.StatScaleModifier.PierceScale;

	InversePayload.FinalStatScaleModifier.MaxHealthScale = -Payload.FinalStatScaleModifier.MaxHealthScale;
	InversePayload.FinalStatScaleModifier.DamageScale = -Payload.FinalStatScaleModifier.DamageScale;
	InversePayload.FinalStatScaleModifier.AttackSpeedScale = -Payload.FinalStatScaleModifier.AttackSpeedScale;
	InversePayload.FinalStatScaleModifier.SkillCooldownScale = -Payload.FinalStatScaleModifier.SkillCooldownScale;
	InversePayload.FinalStatScaleModifier.ProjectileSpeedScale = -Payload.FinalStatScaleModifier.ProjectileSpeedScale;
	InversePayload.FinalStatScaleModifier.RangeScale = -Payload.FinalStatScaleModifier.RangeScale;
	InversePayload.FinalStatScaleModifier.ProjectileCountScale = -Payload.FinalStatScaleModifier.ProjectileCountScale;
	InversePayload.FinalStatScaleModifier.SpreadAngleScale = -Payload.FinalStatScaleModifier.SpreadAngleScale;
	InversePayload.FinalStatScaleModifier.MaxSpeedScale = -Payload.FinalStatScaleModifier.MaxSpeedScale;
	InversePayload.FinalStatScaleModifier.ProjectileScaleScale = -Payload.FinalStatScaleModifier.ProjectileScaleScale;
	InversePayload.FinalStatScaleModifier.PierceScale = -Payload.FinalStatScaleModifier.PierceScale;

	return InversePayload;
}

FMA_RewardTokenPayload AMA_RoomRewardActor::BuildLegacyRewardPayload() const
{
	FMA_RewardTokenPayload Payload;
	Payload.StatModifier = StatModifier;
	Payload.StatScaleModifier = StatScaleModifier;
	Payload.FinalStatScaleModifier = FinalStatScaleModifier;
	Payload.HealAmount = HealAmount;
	Payload.MaxHealthHealRatio = MaxHealthHealRatio;
	Payload.SoulAmount = SoulAmount;
	Payload.Grants = Grants;
	return Payload;
}
